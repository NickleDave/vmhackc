#include <errno.h>
#include <libgen.h>
#include <stdio.h>

#include "code_writer.h"
#include "parser.h"


int translate(char** vm_file_paths, int num_vm_paths, const char* out_path, bool write_init_flag) {

    CodeWriter *writer = new_code_writer();

    if (write_init_flag) write_init(writer);

    /* ---- main loop that translates all vm files ------------------------- */
    for (int i = 0; i < num_vm_paths; i++) {
        Parser *parser = new_parser(vm_file_paths[i]);
        writer_set_filename(writer, basename(vm_file_paths[i]));
        while (parser_advance(parser))
        {
            write_comment(writer, parser->current_line);
            switch (parser->current_command->command_type) {
                case C_ARITHMETIC:
                    write_arithmetic(writer, parser->current_command->arg1);
                    break;
                case C_PUSH:
                case C_POP:
                    write_push_pop(
                        writer,
                        parser->current_command->command_type,
                        parser->current_command->arg1,
                        parser->current_command->arg2
                    );
                    break;
                case C_LABEL:
                    write_label(writer, parser->current_command->arg1);
                    break;
                case C_GOTO:
                    write_goto(writer, parser->current_command->arg1);
                    break;
                case C_IF:
                    write_if(writer, parser->current_command->arg1);
                    break;
                case C_FUNCTION:
                    write_function(
                        writer,
                        parser->current_command->arg1,
                        parser->current_command->arg2
                    );
                    break;
                case C_RETURN:
                    write_return(writer);
                    break;
                case C_CALL:
                    write_call(
                        writer,
                        parser->current_command->arg1,
                        parser->current_command->arg2
                    );
                    break;
            }
        }
        free_parser(parser);
    }
    // We only need to `write_end` if we did *not* `write_init`,
    // since we can assume that the `Sys.vm` file (that `write_init` will `call`)
    // ends with an infinite loop (like `write_end` gives us) after the `Sys.init` function
    if (! write_init_flag) write_end(writer);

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

    for (int i = 0; i < writer->lines->count; i++) {
        fprintf(out_fp, "%s", writer->lines->strings[i]);
    }
    fclose(out_fp);

    free_code_writer(writer);

    return 0;
}