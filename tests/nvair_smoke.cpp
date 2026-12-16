// Run against the built x86_64 compiler without loading the kernel drivers.
#include <nvair2nir/nvair2nir.h>
#include <cstdio>
#include <cstring>

int main() {
    const uint8_t targets[] = {75, 86, 89, 120};
    for (uint8_t sm : targets) {
        NVAirCompiler *compiler = nvair_compiler_create(sm);
        if (!compiler || !nvair_qmd_size(compiler)) {
            std::fprintf(stderr, "SM%u initialization failed\n", sm);
            return 1;
        }
        for (int kind = NVAIR_BUILTIN_FULLSCREEN_VS; kind <= NVAIR_BUILTIN_BUFFER_FILL_CS; ++kind) {
            NVAirShaderResult *shader = nullptr;
            NVAirShaderResult *decoded = nullptr;
            uint8_t key[32] = {sm, static_cast<uint8_t>(kind)};
            uint8_t *blob = nullptr;
            size_t size = 0;
            if (nvair_compile_builtin_shader(compiler, static_cast<NVAirBuiltinShader>(kind), &shader) != NVAIR_OK ||
                !shader || !shader->code_size || !shader->code ||
                nvair_result_serialize(shader, key, &blob, &size) != NVAIR_OK ||
                nvair_result_deserialize(blob, size, key, sm, &decoded) != NVAIR_OK ||
                !decoded || !decoded->code || decoded->code_size != shader->code_size ||
                std::memcmp(shader->code, decoded->code, shader->code_size)) {
                std::fprintf(stderr, "SM%u builtin %d failed\n", sm, kind);
                return 1;
            }
            std::printf("SM%u builtin %d: %u bytes OK\n", sm, kind, static_cast<unsigned>(shader->code_size));
            nvair_free_blob(blob);
            nvair_result_destroy(decoded);
            nvair_result_destroy(shader);
        }
        nvair_compiler_destroy(compiler);
    }
}
