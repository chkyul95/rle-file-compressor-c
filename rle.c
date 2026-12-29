#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#endif

typedef enum : int {
    MODE_DECOMPRESS = 1,
    MODE_COMPRESS = 2,
} ProgramMode;

typedef struct {
    char* inFileName;
    char* outFileName;
    ProgramMode mode;
} Config;

static int Decompress(FILE* inFile, FILE* outFile) {
    while (true) {
        int ch = getc(inFile);
        if (ch == EOF) break;
        
        int count = getc(inFile);
        if (count == EOF) {
            fprintf(stderr, "Error: input file is invalid.\n");
            return 1;
        }
        
        for (auto i = 0; i < count; ++i) {
            putc(ch, outFile);
        }
    }
    return 0;
}

static void Compress(FILE* inFile, FILE* outFile) {
    int ch = getc(inFile);
    if (ch == EOF) return;
    
    int repeatCount = 1;
    int next_ch;
    while ((next_ch = getc(inFile)) != EOF) {
        if (next_ch == ch) {
            if (repeatCount == 255) {
                putc(ch, outFile);
                putc(repeatCount, outFile);
                repeatCount = 1;
            } else {
                repeatCount++;
            }
        } else {
            putc(ch, outFile);
            putc(repeatCount, outFile);
            repeatCount = 1;
            ch = next_ch;
        }
    }
    putc(ch, outFile);
    putc(repeatCount, outFile);
}

[[nodiscard]] static Config ParseArgs(int argc, char* argv[]) {
    Config config = {};
    for (int i = 1; i < argc; ++i) {
        if (strcmp(argv[i], "-c") == 0 || strcmp(argv[i], "--compress") == 0) {
            config.mode = MODE_COMPRESS;
        } else if (strcmp(argv[i], "-d") == 0 || strcmp(argv[i], "--decompress") == 0) {
            config.mode = MODE_DECOMPRESS;
        } else if (strcmp(argv[i], "-i") == 0 && i + 1 < argc) {
            config.inFileName = argv[++i];
        } else if (strcmp(argv[i], "-o") == 0 && i + 1 < argc) {
            config.outFileName = argv[++i];
        } else {
            fprintf(stderr, "Unknown option: %s\n", argv[i]);
            return config;
        }
    }
    return config;
}

int main(int argc, char* argv[]) {
#ifdef _WIN32
    _setmode(_fileno(stdin), _O_BINARY);
    _setmode(_fileno(stdout), _O_BINARY);
#endif
    auto cfg = ParseArgs(argc, argv);
    
    if (cfg.mode != MODE_DECOMPRESS && cfg.mode != MODE_COMPRESS) {
        fprintf(stderr, "Usage: %s [-c|-d] -i <input_file> -o <output_file>\n", argv[0]);
        return 1;
    }
    
    FILE* ifp = nullptr;
    FILE* ofp = nullptr;
    
    if (cfg.inFileName != nullptr && cfg.outFileName != nullptr && strcmp(cfg.inFileName, cfg.outFileName) == 0) {
        fprintf(stderr, "Error: input file and output file cannot be the same file.\n");
        return 1;
    }
    
    if (cfg.inFileName == nullptr) {
        ifp = stdin;
    } else {
        ifp = fopen(cfg.inFileName, "rb");
        if (ifp == nullptr) {
            fprintf(stderr, "Error: failed to open input file: %s\n", cfg.inFileName);
            return 1;
        }
    }
    if (cfg.outFileName == nullptr) {
        ofp = stdout;
    } else {
        ofp = fopen(cfg.outFileName, "wb");
        if (ofp == nullptr) {
            if (ifp != stdin) fclose(ifp);
            fprintf(stderr, "Error: failed to open output file: %s\n", cfg.outFileName);
            return 1;
        }
    }
    
    int return_val = 0;
    
    if (cfg.mode == MODE_DECOMPRESS) {
        return_val = Decompress(ifp, ofp);
    } else if (cfg.mode == MODE_COMPRESS) {
        Compress(ifp, ofp);
    }
    
    
    if (ifp && ifp != stdin) fclose(ifp);
    if (ofp && ofp != stdout) fclose(ofp);
    
    if (return_val != 0 && cfg.outFileName != nullptr) {
        remove(cfg.outFileName);
    }
    
    return return_val;
}
