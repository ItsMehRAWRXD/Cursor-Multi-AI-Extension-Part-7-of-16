#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>

// Enhanced IDE modules
extern void print_highlighted_line(const char* line);
extern void terminal_loop(void);
extern void run_build_system(const char* project_path);
extern void git_operations(const char* operation, const char* arg);
extern int load_plugin(const char* path);
extern void unload_plugins(void);
extern int execute_plugin_command(const char* cmd);
extern int ai_query(const char* service, const char* prompt);
extern void list_plugins(void);

// π-snapshot-cache integration
extern int generate_cache(const char* binary_path, const char* cache_path);
extern void* load_cache_manifest(const char* cache_path);
extern int patch_cache_offset(const char* cache_path, long offset, const void* data, size_t size);
extern int inject_assembly(const char* cache_path, long offset, const char* asm_code);
extern void cache_commands(void);

// Reverse engineering
extern void reverse_to_source(const char* binary_path, const char* output_path);
extern void extract_strings(const char* binary_path);
extern void analyze_binary(const char* binary_path);

// Zero-config toolchain
extern int compile_with_reverse_tool(const char* source_file);
extern int compile_any_language(const char* file);
extern void create_templates(void);
extern void test_all_languages(void);
extern void toolchain_commands(void);
extern void show_toolchain_info(void);

typedef struct {
    char* buffer;
    size_t size;
    size_t capacity;
    char* filename;
} TextBuffer;

typedef struct {
    TextBuffer* buffers[32];
    int buffer_count;
    int active_buffer;
    char project_path[1024];
} IDE;

static IDE g_ide = {0};

TextBuffer* buffer_create(const char* filename) {
    TextBuffer* buf = malloc(sizeof(TextBuffer));
    buf->capacity = 4096;
    buf->buffer = malloc(buf->capacity);
    buf->size = 0;
    buf->filename = strdup(filename);
    return buf;
}

int load_file(const char* path, TextBuffer* buf) {
    FILE* f = fopen(path, "rb");
    if (!f) return -1;
    
    fseek(f, 0, SEEK_END);
    long size = ftell(f);
    fseek(f, 0, SEEK_SET);
    
    if (size > buf->capacity) {
        buf->capacity = size + 1;
        buf->buffer = realloc(buf->buffer, buf->capacity);
    }
    
    buf->size = fread(buf->buffer, 1, size, f);
    buf->buffer[buf->size] = '\0';
    fclose(f);
    return 0;
}

int save_file(TextBuffer* buf) {
    FILE* f = fopen(buf->filename, "wb");
    if (!f) return -1;
    fwrite(buf->buffer, 1, buf->size, f);
    fclose(f);
    return 0;
}

void show_startup_screen() {
    printf("\n=== Portable IDE ===\n");
    printf("1. Open Project/Solution\n");
    printf("2. Clone Repository\n");
    printf("3. Open Local Folder\n");
    printf("4. Create New Project\n");
    printf("5. Continue Without Code\n");
    printf("Choice: ");
}

void create_project() {
    char name[256];
    printf("Project name: ");
    fgets(name, sizeof(name), stdin);
    name[strcspn(name, "\n")] = 0;
    
    mkdir(name, 0755);
    snprintf(g_ide.project_path, sizeof(g_ide.project_path), "%s", name);
    
    char main_path[512];
    snprintf(main_path, sizeof(main_path), "%s/main.c", name);
    FILE* f = fopen(main_path, "w");
    fprintf(f, "#include <stdio.h>\n\nint main() {\n    printf(\"Hello World!\\n\");\n    return 0;\n}\n");
    fclose(f);
    
    printf("Created project: %s\n", name);
}

void open_folder() {
    printf("Folder path: ");
    fgets(g_ide.project_path, sizeof(g_ide.project_path), stdin);
    g_ide.project_path[strcspn(g_ide.project_path, "\n")] = 0;
    printf("Opened: %s\n", g_ide.project_path);
    
    // Auto-load common plugins
    load_plugin("plugins/c_support.so");
    load_plugin("plugins/git_integration.so");
}

void show_file_with_syntax(const char* filename) {
    FILE* f = fopen(filename, "r");
    if (!f) {
        printf("Cannot open file: %s\n", filename);
        return;
    }
    
    char line[512];
    int line_num = 1;
    
    printf("\n=== %s ===\n", filename);
    while (fgets(line, sizeof(line), f)) {
        printf("%4d: ", line_num++);
        print_highlighted_line(line);
    }
    fclose(f);
}

void editor_loop() {
    char input[1024];
    
    printf("\nEnhanced IDE Commands:\n");
    printf("  open <file>     - Open file with syntax highlighting\n");
    printf("  view <file>     - View file with line numbers\n");
    printf("  save            - Save current buffer\n");
    printf("  build           - Auto-detect and run build system\n");
    printf("  run             - Execute built program\n");
    printf("  terminal        - Open integrated terminal\n");
    printf("  git <cmd> <arg> - Git operations (status, add, commit, clone)\n");
    printf("  ai <service> <prompt> - Query AI service\n");
    printf("  plugin <path>   - Load plugin\n");
    printf("  plugins         - List loaded plugins\n");
    printf("  cache <binary>  - Generate π-snapshot-cache\n");
    printf("  manifest <cache> - Show cache manifest\n");
    printf("  patch <cache> <off> <data> - Patch cache at offset\n");
    printf("  inject <cache> <off> <asm> - Inject assembly\n");
    printf("  reverse <binary> <output> - Reverse binary to C source\n");
    printf("  strings <binary> - Extract strings from binary\n");
    printf("  analyze <binary> - Analyze binary structure\n");
    printf("  compile <file>  - Compile any language (zero-config)\n");
    printf("  templates       - Create language templates\n");
    printf("  test-all        - Test all language compilation\n");
    printf("  toolchain-info  - Show toolchain information\n");
    printf("  help            - Show this help\n");
    printf("  quit/exit       - Exit IDE\n");
    
    while (1) {
        printf("\n[%s] > ", g_ide.project_path);
        if (!fgets(input, sizeof(input), stdin)) break;
        
        input[strcspn(input, "\n")] = 0;
        
        if (strcmp(input, "quit") == 0 || strcmp(input, "exit") == 0) break;
        
        // Try plugin commands first
        if (execute_plugin_command(input)) continue;
        
        if (strncmp(input, "open ", 5) == 0) {
            char* filename = input + 5;
            TextBuffer* buf = buffer_create(filename);
            if (load_file(filename, buf) == 0) {
                g_ide.buffers[g_ide.buffer_count++] = buf;
                printf("Opened: %s (%zu bytes)\n", filename, buf->size);
            } else {
                printf("Failed to open: %s\n", filename);
                free(buf);
            }
        }
        else if (strncmp(input, "view ", 5) == 0) {
            show_file_with_syntax(input + 5);
        }
        else if (strcmp(input, "save") == 0) {
            if (g_ide.buffer_count > 0) {
                TextBuffer* buf = g_ide.buffers[g_ide.active_buffer];
                if (save_file(buf) == 0) {
                    printf("Saved: %s\n", buf->filename);
                } else {
                    printf("Save failed\n");
                }
            }
        }
        else if (strcmp(input, "build") == 0) {
            // Try zero-config compilation first
            printf("π Attempting zero-config build...\n");
            if (compile_any_language("main.c") != 0) {
                printf("π Falling back to traditional build system...\n");
                run_build_system(g_ide.project_path);
            }
        }
        else if (strcmp(input, "run") == 0) {
            system("./main");
        }
        else if (strcmp(input, "terminal") == 0) {
            terminal_loop();
        }
        else if (strncmp(input, "git ", 4) == 0) {
            char* args = input + 4;
            char* space = strchr(args, ' ');
            if (space) {
                *space = '\0';
                git_operations(args, space + 1);
            } else {
                git_operations(args, "");
            }
        }
        else if (strncmp(input, "ai ", 3) == 0) {
            char* args = input + 3;
            char* space = strchr(args, ' ');
            if (space) {
                *space = '\0';
                ai_query(args, space + 1);
            } else {
                printf("Usage: ai <service> <prompt>\n");
            }
        }
        else if (strncmp(input, "plugin ", 7) == 0) {
            load_plugin(input + 7);
        }
        else if (strcmp(input, "plugins") == 0) {
            list_plugins();
        }
        else if (strncmp(input, "cache ", 6) == 0) {
            char cache_name[256];
            snprintf(cache_name, sizeof(cache_name), "%s.cache", input + 6);
            generate_cache(input + 6, cache_name);
        }
        else if (strncmp(input, "manifest ", 9) == 0) {
            void* manifest = load_cache_manifest(input + 9);
            if (manifest) {
                printf("π Cache manifest loaded\n");
                free(manifest);
            } else {
                printf("Failed to load manifest\n");
            }
        }
        else if (strncmp(input, "patch ", 6) == 0) {
            char* args = input + 6;
            char* cache = strtok(args, " ");
            char* offset_str = strtok(NULL, " ");
            char* data = strtok(NULL, " ");
            if (cache && offset_str && data) {
                long offset = strtol(offset_str, NULL, 0);
                patch_cache_offset(cache, offset, data, strlen(data));
            } else {
                printf("Usage: patch <cache> <offset> <data>\n");
            }
        }
        else if (strncmp(input, "inject ", 7) == 0) {
            char* args = input + 7;
            char* cache = strtok(args, " ");
            char* offset_str = strtok(NULL, " ");
            char* asm_code = strtok(NULL, "");
            if (cache && offset_str && asm_code) {
                long offset = strtol(offset_str, NULL, 0);
                inject_assembly(cache, offset, asm_code);
            } else {
                printf("Usage: inject <cache> <offset> <assembly>\n");
            }
        }
        else if (strncmp(input, "reverse ", 8) == 0) {
            char* args = input + 8;
            char* binary = strtok(args, " ");
            char* output = strtok(NULL, " ");
            if (binary && output) {
                reverse_to_source(binary, output);
            } else {
                printf("Usage: reverse <binary> <output.c>\n");
            }
        }
        else if (strncmp(input, "strings ", 8) == 0) {
            extract_strings(input + 8);
        }
        else if (strncmp(input, "analyze ", 8) == 0) {
            analyze_binary(input + 8);
        }
        else if (strncmp(input, "compile ", 8) == 0) {
            compile_any_language(input + 8);
        }
        else if (strcmp(input, "templates") == 0) {
            create_templates();
        }
        else if (strcmp(input, "test-all") == 0) {
            test_all_languages();
        }
        else if (strcmp(input, "toolchain-info") == 0) {
            show_toolchain_info();
        }
        else if (strcmp(input, "help") == 0) {
            printf("Enhanced IDE Commands: open, view, save, build, run, terminal, git, ai, plugin, plugins, cache, manifest, patch, inject, reverse, strings, analyze, compile, templates, test-all, toolchain-info, help, quit\n");
            cache_commands();
            printf("\nπ Reverse Engineering:\n");
            printf("  reverse <binary> <output.c> - Disassemble to pseudo-C\n");
            printf("  strings <binary>            - Extract printable strings\n");
            printf("  analyze <binary>            - Binary format analysis\n");
            toolchain_commands();
        }
        else {
            printf("Unknown command. Type 'help' for available commands.\n");
        }
    }
    
    unload_plugins();
}

int ide_main() {
    int choice;
    
    show_startup_screen();
    scanf("%d", &choice);
    getchar();
    
    switch (choice) {
        case 1:
            printf("Project/Solution support not implemented\n");
            break;
        case 2: {
            char repo_url[512];
            printf("Repository URL: ");
            fgets(repo_url, sizeof(repo_url), stdin);
            repo_url[strcspn(repo_url, "\n")] = 0;
            git_operations("clone", repo_url);
            
            // Extract project name from URL
            char* last_slash = strrchr(repo_url, '/');
            if (last_slash) {
                char* project_name = last_slash + 1;
                char* dot = strrchr(project_name, '.');
                if (dot) *dot = '\0';
                strcpy(g_ide.project_path, project_name);
            }
            editor_loop();
            break;
        }
        case 3:
            open_folder();
            editor_loop();
            break;
        case 4:
            create_project();
            editor_loop();
            break;
        case 5:
            strcpy(g_ide.project_path, ".");
            editor_loop();
            break;
        default:
            printf("Invalid choice\n");
            return 1;
    }
    
    return 0;
}