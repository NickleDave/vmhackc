#include <errno.h>
#include <stdio.h>

#include "code_writer.h"
#include "parser.h"


int translate(char** vm_file_paths, int num_vm_paths, const char* out_path) {

    CodeWriter* writer_ptr = new_code_writer();

    /* ---- main loop that translates all vm files ------------------------- */
    for (int i = 0; i < num_vm_paths; i++) {
        Parser* parser_ptr = new_parser(vm_file_paths[i]);
        while (parser_has_more_commands(parser_ptr))
        {
            ParsedLine parsed_line = parser_advance(parser_ptr);
            switch (parsed_line.command_type) {
                case C_ARITHMETIC:
                    write_arithmetic(writer_ptr, parsed_line.arg1);
                case C_PUSH:
                case C_POP:
                    write_push_pop(writer_ptr, parsed_line.command_type, parsed_line.arg1, parsed_line.arg2);
            }
        }
        free_parser(parser_ptr);
    }

    /* ---- save output file -------------------------------------------------- */
    FILE* out_fp = fopen(out_path, "w");
    if (out_fp == NULL) {
        fprintf(
            stderr,
            "assemble: error opening `out_path`:\n%s\n%s\n",
            out_path,
            strerror(errno)
        );
    }

    for (int i = 0; i < writer_ptr->lines->count; i++) {
        fprintf(out_fp, "%s\n", writer_ptr->lines->strings[i]);
    }

    free_code_writer(writer_ptr);

    return 0;
}