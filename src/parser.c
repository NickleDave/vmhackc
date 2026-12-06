#include <errno.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "parser.h"


/**
 * @brief: make a new Parser instance
 */
Parser* new_parser(const char *vm_file_path) {
    Parser *parser = NULL;
    parser = (Parser*) malloc(sizeof(Parser));
    if (parser == NULL) {
        fprintf(stderr, "new_parser: malloc error\n%s\n", strerror(errno));
        exit(EXIT_FAILURE);
    }

    parser->file_pointer = fopen(vm_file_path, "r");
    if (parser->file_pointer == NULL) {
        fprintf(
            stderr,
            "new_parser: error in call to `fopen` with `vm_file_path`:'%s'\n%s\n",
            vm_file_path, strerror(errno)
        );
        free(parser);
        exit(EXIT_FAILURE);
    }

    parser->vm_file_path = strdup(vm_file_path);
    if (parser->vm_file_path == NULL) {
        fprintf(
            stderr,
            "new_parser: error in call to `strdup` with `vm_file_path`:'%s'\n%s\n",
            vm_file_path, strerror(errno)
        );
        free(parser);
        exit(EXIT_FAILURE);
    }

    return parser;
}


/**
 * @brief: free a Parser instance
 */
void free_parser(Parser *parser) {
    free(parser->vm_file_path);
    free(parser->file_pointer);
    free(parser);
}


/**
 * @brief: returns true if Parser has more commands (lines)
 */
bool parser_has_more_commands(Parser *parser) {
    return (feof(parser->file_pointer) == 0) ? true : false;
}


/**
 * @brief: advances Parser by one line
 * @param: parser
 * @return: bool
 */
bool parser_advance(Parser *parser) {
    char* line = NULL;
    size_t len = 0;
    ssize_t read;
    read = getline(&line, &len, parser->file_pointer);
    if (read == -1) {
        fprintf(stderr, "parser_advance: -1 from getline\n");
        exit(EXIT_FAILURE);
    }
}
