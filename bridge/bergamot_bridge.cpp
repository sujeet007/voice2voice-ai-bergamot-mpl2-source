#include "bergamot_bridge.h"

#include <algorithm>
#include <cstdio>
#include <cstring>
#include <exception>
#include <fstream>
#include <memory>
#include <mutex>
#include <sstream>
#include <string>
#include <sys/stat.h>
#include <vector>

#include "translator/parser.h"
#include "translator/response.h"
#include "translator/response_options.h"
#include "translator/service.h"
#include "translator/translation_model.h"

namespace {

constexpr size_t kMaxInputBytes = 4096;
constexpr uint64_t kBinaryModelVersion = 1;

void WriteBuf(char* dst, size_t cap, const std::string& msg) {
    if (dst == nullptr || cap == 0) {
        return;
    }
    const size_t n = std::min(msg.size(), cap - 1);
    if (n > 0) {
        std::memcpy(dst, msg.data(), n);
    }
    dst[n] = '\0';
}

bool IsDir(const std::string& p) {
    struct stat st {};
    return stat(p.c_str(), &st) == 0 && S_ISDIR(st.st_mode);
}

std::string JoinPath(const std::string& dir, const std::string& name) {
    if (dir.empty()) {
        return name;
    }
    if (dir.back() == '/') {
        return dir + name;
    }
    return dir + "/" + name;
}

bool CheckFile(const std::string& path, uint64_t min_bytes, uint64_t& out_sz, std::string& err) {
    struct stat st {};
    if (stat(path.c_str(), &st) != 0 || !S_ISREG(st.st_mode)) {
        err = "Missing translation file: " + path;
        return false;
    }
    const uint64_t sz = static_cast<uint64_t>(st.st_size);
    if (sz < min_bytes) {
        err = "Truncated translation file (" + std::to_string(sz) + " B): " + path;
        return false;
    }
    out_sz = sz;
    return true;
}

bool CheckBinaryHeader(const std::string& model_path, std::string& err) {
    std::ifstream ifs(model_path, std::ios::binary);
    if (!ifs.is_open()) {
        err = "Unable to open model file: " + model_path;
        return false;
    }
    uint64_t ver = 0;
    uint64_t num_headers = 0;
    ifs.read(reinterpret_cast<char*>(&ver), sizeof(ver));
    ifs.read(reinterpret_cast<char*>(&num_headers), sizeof(num_headers));
    if (!ifs || ver != kBinaryModelVersion || num_headers == 0 || num_headers > 100000ULL) {
        err = "Invalid Marian binary header in: " + model_path;
        return false;
    }
    return true;
}

std::string BuildYamlConfig(const std::string& dir, const std::string& pair_tag) {
    const std::string model_p = JoinPath(dir, "model." + pair_tag + ".intgemm.alphas.bin");
    const std::string vocab_p = JoinPath(dir, "vocab." + pair_tag + ".spm");
    const std::string lex_p = JoinPath(dir, "lex.50.50." + pair_tag + ".s2t.bin");

    std::ostringstream os;
    os << "models:\n"
       << "  - \"" << model_p << "\"\n"
       << "vocabs:\n"
       << "  - \"" << vocab_p << "\"\n"
       << "  - \"" << vocab_p << "\"\n"
       << "shortlist:\n"
       << "  - \"" << lex_p << "\"\n"
       << "  - 50\n"
       << "  - 50\n"
       << "  - 0\n"
       << "beam-size: 1\n"
       << "normalize: 1.0\n"
       << "word-penalty: 0\n"
       << "mini-batch-words: 512\n"
       << "workspace: 128\n"
       << "max-length-factor: 2.0\n"
       << "gemm-precision: int8shiftAlphaAll\n"
       << "ssplit-mode: wrapped_text\n"
       << "skip-cost: true\n"
       << "quiet: true\n"
       << "quiet-translation: true\n";
    return os.str();
}

}  // namespace

struct V2VBergamotHandle {
    std::mutex mu;
    std::unique_ptr<marian::bergamot::BlockingService> service;
    std::shared_ptr<marian::bergamot::TranslationModel> zhen_model;
    std::shared_ptr<marian::bergamot::TranslationModel> enhi_model;
};

extern "C" int v2v_bergamot_validate_dir(
    const char* pack_dir,
    const char* pair_tag,
    uint64_t* out_total_bytes,
    char* err_buf,
    size_t err_cap) {
    if (pack_dir == nullptr || pair_tag == nullptr) {
        WriteBuf(err_buf, err_cap, "Null directory or pair tag");
        return -1;
    }
    const std::string dir(pack_dir);
    const std::string tag(pair_tag);
    if (!IsDir(dir)) {
        WriteBuf(err_buf, err_cap, "Missing translation pack directory: " + dir);
        return -1;
    }

    uint64_t s1 = 0, s2 = 0, s3 = 0;
    std::string err;
    const std::string model_p = JoinPath(dir, "model." + tag + ".intgemm.alphas.bin");
    const std::string vocab_p = JoinPath(dir, "vocab." + tag + ".spm");
    const std::string lex_p = JoinPath(dir, "lex.50.50." + tag + ".s2t.bin");

    if (!CheckFile(model_p, 1024ULL * 1024ULL, s1, err) ||
        !CheckFile(vocab_p, 64ULL * 1024ULL, s2, err) ||
        !CheckFile(lex_p, 64ULL * 1024ULL, s3, err) ||
        !CheckBinaryHeader(model_p, err)) {
        WriteBuf(err_buf, err_cap, err);
        return -1;
    }

    if (out_total_bytes != nullptr) {
        *out_total_bytes = s1 + s2 + s3;
    }
    WriteBuf(err_buf, err_cap, "");
    return 0;
}

extern "C" V2VBergamotHandle* v2v_bergamot_create(
    const char* zhen_dir,
    const char* enhi_dir,
    char* err_buf,
    size_t err_cap) {
    if (zhen_dir == nullptr || enhi_dir == nullptr) {
        WriteBuf(err_buf, err_cap, "Null model directory");
        return nullptr;
    }

    char v_err[512] = {0};
    if (v2v_bergamot_validate_dir(zhen_dir, "zhen", nullptr, v_err, sizeof(v_err)) != 0 ||
        v2v_bergamot_validate_dir(enhi_dir, "enhi", nullptr, v_err, sizeof(v_err)) != 0) {
        WriteBuf(err_buf, err_cap, v_err);
        return nullptr;
    }

    try {
        auto handle = std::make_unique<V2VBergamotHandle>();
        marian::bergamot::BlockingService::Config svc_cfg;
        svc_cfg.cacheSize = 0;
        handle->service = std::make_unique<marian::bergamot::BlockingService>(svc_cfg);

        auto zhen_opts = marian::bergamot::parseOptionsFromString(
            BuildYamlConfig(zhen_dir, "zhen"), /*validate=*/false);
        auto enhi_opts = marian::bergamot::parseOptionsFromString(
            BuildYamlConfig(enhi_dir, "enhi"), /*validate=*/false);

        handle->zhen_model = std::make_shared<marian::bergamot::TranslationModel>(
            zhen_opts, marian::bergamot::MemoryBundle{}, 1);
        handle->enhi_model = std::make_shared<marian::bergamot::TranslationModel>(
            enhi_opts, marian::bergamot::MemoryBundle{}, 1);

        WriteBuf(err_buf, err_cap, "");
        return handle.release();
    } catch (const std::exception& e) {
        WriteBuf(err_buf, err_cap, e.what());
        return nullptr;
    } catch (...) {
        WriteBuf(err_buf, err_cap, "Unknown Bergamot initialization error");
        return nullptr;
    }
}

extern "C" int v2v_bergamot_translate_zh_hi(
    V2VBergamotHandle* handle,
    const char* zh_text,
    char* out_buf,
    size_t out_cap,
    char* err_buf,
    size_t err_cap) {
    if (handle == nullptr || zh_text == nullptr || out_buf == nullptr || out_cap == 0) {
        WriteBuf(err_buf, err_cap, "Invalid translation arguments");
        return -1;
    }
    const size_t in_len = std::strlen(zh_text);
    if (in_len == 0) {
        out_buf[0] = '\0';
        return 0;
    }
    if (in_len > kMaxInputBytes) {
        WriteBuf(err_buf, err_cap, "Input exceeds bounded 4096-byte limit");
        return -1;
    }

    try {
        std::lock_guard<std::mutex> lock(handle->mu);
        std::vector<std::string> inputs{std::string(zh_text, in_len)};
        marian::bergamot::ResponseOptions ro;
        std::vector<marian::bergamot::ResponseOptions> opts{ro};
        auto responses = handle->service->pivotMultiple(
            handle->zhen_model,
            handle->enhi_model,
            std::move(inputs),
            opts);
        if (responses.empty()) {
            out_buf[0] = '\0';
            return 0;
        }
        WriteBuf(out_buf, out_cap, responses[0].getTranslatedText());
        WriteBuf(err_buf, err_cap, "");
        return 0;
    } catch (const std::exception& e) {
        WriteBuf(err_buf, err_cap, e.what());
        return -1;
    } catch (...) {
        WriteBuf(err_buf, err_cap, "Unknown Bergamot pivot translation error");
        return -1;
    }
}

extern "C" int v2v_bergamot_translate_hop(
    V2VBergamotHandle* handle,
    int hop_index,
    const char* input_text,
    char* out_buf,
    size_t out_cap,
    char* err_buf,
    size_t err_cap) {
    if (handle == nullptr || input_text == nullptr || out_buf == nullptr || out_cap == 0) {
        WriteBuf(err_buf, err_cap, "Invalid hop translation arguments");
        return -1;
    }
    const size_t in_len = std::strlen(input_text);
    if (in_len == 0) {
        out_buf[0] = '\0';
        return 0;
    }
    if (in_len > kMaxInputBytes) {
        WriteBuf(err_buf, err_cap, "Input exceeds bounded 4096-byte limit");
        return -1;
    }

    try {
        std::lock_guard<std::mutex> lock(handle->mu);
        auto model = (hop_index == 0) ? handle->zhen_model : handle->enhi_model;
        std::vector<std::string> inputs{std::string(input_text, in_len)};
        marian::bergamot::ResponseOptions ro;
        std::vector<marian::bergamot::ResponseOptions> opts{ro};
        auto responses = handle->service->translateMultiple(model, std::move(inputs), opts);
        if (responses.empty()) {
            out_buf[0] = '\0';
            return 0;
        }
        WriteBuf(out_buf, out_cap, responses[0].getTranslatedText());
        WriteBuf(err_buf, err_cap, "");
        return 0;
    } catch (const std::exception& e) {
        WriteBuf(err_buf, err_cap, e.what());
        return -1;
    } catch (...) {
        WriteBuf(err_buf, err_cap, "Unknown Bergamot hop translation error");
        return -1;
    }
}

extern "C" void v2v_bergamot_destroy(V2VBergamotHandle* handle) {
    delete handle;
}

extern "C" const char* v2v_bergamot_version(void) {
    return "mozilla-translations-69c16b73-arm64-ruy";
}
