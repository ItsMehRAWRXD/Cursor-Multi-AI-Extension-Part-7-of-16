#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

typedef struct {
    long offset;
    int size;
    long hash;
} CacheSection;

typedef struct {
    char name[256];
    long total_size;
    char created[64];
    CacheSection* sections;
    int section_count;
} CacheManifest;

// Generate cache from compiled binary
int generate_cache(const char* binary_path, const char* cache_path) {
    char cmd[1024];
    snprintf(cmd, sizeof(cmd), "java --source 21 PiSnapshotCache.java %s %s", binary_path, cache_path);
    
    int result = system(cmd);
    if (result == 0) {
        printf("π Cache generated: %s\n", cache_path);
        return 0;
    } else {
        printf("Cache generation failed\n");
        return -1;
    }
}

// Extract manifest from cache
CacheManifest* load_cache_manifest(const char* cache_path) {
    char cmd[1024];
    snprintf(cmd, sizeof(cmd), "%s 2>/dev/null | head -20", cache_path);
    
    FILE* pipe = popen(cmd, "r");
    if (!pipe) return NULL;
    
    CacheManifest* manifest = malloc(sizeof(CacheManifest));
    char line[512];
    
    // Parse JSON manifest (simplified)
    while (fgets(line, sizeof(line), pipe)) {
        if (strstr(line, "\"name\":")) {
            sscanf(line, "  \"name\": \"%255[^\"]\"", manifest->name);
        }
        else if (strstr(line, "\"totalSize\":")) {
            sscanf(line, "  \"totalSize\": %ld", &manifest->total_size);
        }
        else if (strstr(line, "\"created\":")) {
            sscanf(line, "  \"created\": \"%63[^\"]\"", manifest->created);
        }
    }
    
    pclose(pipe);
    return manifest;
}

// Patch binary at specific offset
int patch_cache_offset(const char* cache_path, long offset, const void* data, size_t size) {
    // Extract original binary
    char temp_path[] = "/tmp/cache_extract_XXXXXX";
    int fd = mkstemp(temp_path);
    if (fd == -1) return -1;
    close(fd);
    
    char cmd[1024];
    snprintf(cmd, sizeof(cmd), "%s > %s", cache_path, temp_path);
    system(cmd);
    
    // Apply patch
    FILE* f = fopen(temp_path, "r+b");
    if (!f) return -1;
    
    fseek(f, offset, SEEK_SET);
    fwrite(data, 1, size, f);
    fclose(f);
    
    // Regenerate cache
    generate_cache(temp_path, cache_path);
    unlink(temp_path);
    
    printf("π Patched offset %ld (%zu bytes)\n", offset, size);
    return 0;
}

// Assembly helper: inject code at offset
int inject_assembly(const char* cache_path, long offset, const char* asm_code) {
    // Compile assembly to bytes
    char asm_file[] = "/tmp/inject_XXXXXX.s";
    char obj_file[] = "/tmp/inject_XXXXXX.o";
    
    FILE* f = fopen(asm_file, "w");
    fprintf(f, ".text\n%s\n", asm_code);
    fclose(f);
    
    char cmd[1024];
    snprintf(cmd, sizeof(cmd), "as -64 %s -o %s", asm_file, obj_file);
    if (system(cmd) != 0) {
        unlink(asm_file);
        return -1;
    }
    
    // Extract machine code
    snprintf(cmd, sizeof(cmd), "objcopy -O binary %s /tmp/inject.bin", obj_file);
    system(cmd);
    
    // Read binary data
    FILE* bin = fopen("/tmp/inject.bin", "rb");
    fseek(bin, 0, SEEK_END);
    long size = ftell(bin);
    fseek(bin, 0, SEEK_SET);
    
    void* data = malloc(size);
    fread(data, 1, size, bin);
    fclose(bin);
    
    // Patch cache
    int result = patch_cache_offset(cache_path, offset, data, size);
    
    // Cleanup
    free(data);
    unlink(asm_file);
    unlink(obj_file);
    unlink("/tmp/inject.bin");
    
    return result;
}

// IDE integration commands
void cache_commands() {
    printf("\nπ Cache Commands:\n");
    printf("  cache <binary>      - Generate cache from compiled binary\n");
    printf("  manifest <cache>    - Show cache manifest\n");
    printf("  patch <cache> <off> <data> - Patch bytes at offset\n");
    printf("  inject <cache> <off> <asm>  - Inject assembly at offset\n");
    printf("  link <cache1> <cache2>      - Link two caches\n");
}