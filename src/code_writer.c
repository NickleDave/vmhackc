#define _GNU_SOURCE  // for asprintf

#include <errno.h>

#include "code_writer.h"
#include "parser.h"
#include "string_array.h"


/* ---- CodeWriter functions that emit assembly snippets --------------------- */
/* "Templates" used by arithmetic helper functions to make them more DRY */
/* Start of template for unary operators: neg, not*/
#define POP_ONE_VAL     "    @SP\n"     \
                        "    A=M\n"     \
                        "    A=A-1\n"
/* Start of template for binary operators: add, sub, and, or */
#define POP_TWO_VALS    POP_ONE_VAL     \
                        "    D=M\n"     \
                        "    A=A-1\n"
/* End of template for binary operators: add, sub*/
#define PUSHBINARY      "    M=D\n"     \
                        "    D=A\n"     \
                        "    @SP\n"     \
                        "    M=D+1\n"
/* Start of template for binary logic operators: eq, gt, lt */
#define STARTLOGIC      "    @SP\n"     \
                        "    M=M-1\n"   \
                        "    A=M\n"     \
                        "    D=M\n"     \
                        "    @SP\n"     \
                        "    M=M-1\n"   \
                        "    A=M\n"     \
                        "    D=M-D\n"
/* End of template for binary logic operators: eq, gt, lt */
#define ENDLOGIC        "    @SP\n"     \
                        "    A=M\n"     \
                        "    M=D\n"     \
                        "    @SP\n"     \
                        "    M=M+1\n"

#define EQ              STARTLOGIC      \
                        "    @ISEQUAL_%d\n"\
                        "    D;JEQ\n"   \
                        "    @ISNOTEQUAL_%d\n"\
                        "    0;JMP\n"   \
                        "(ISEQUAL_%d)\n"\
                        "    D=-1\n"    \
                        "    @EQUALEND_%d\n"\
                        "    0;JMP\n"   \
                        "(ISNOTEQUAL_%d)\n"\
                        "    D=0\n"     \
                        "    @EQUALEND_%d\n"\
                        "    0;JMP\n"   \
                        "(EQUALEND_%d)\n"\
                        ENDLOGIC

#define GT              STARTLOGIC      \
                        "    @ISGT_%d\n"\
                        "    D;JGT\n"   \
                        "    @ISNOTGT_%d\n"\
                        "    0;JMP\n"   \
                        "(ISGT_%d)\n"   \
                        "    D=-1\n"    \
                        "    @GTEND_%d\n"\
                        "    0;JMP\n"   \
                        "(ISNOTGT_%d)\n"\
                        "    D=0\n"     \
                        "    @GTEND_%d\n"\
                        "    0;JMP\n"   \
                        "(GTEND_%d)\n"\
                        ENDLOGIC

#define LT              STARTLOGIC      \
                        "    @ISLT_%d\n"\
                        "    D;JLT\n"   \
                        "    @ISNOTLT_%d\n"\
                        "    0;JMP\n"   \
                        "(ISLT_%d)\n"   \
                        "    D=-1\n"    \
                        "    @LTEND_%d\n"\
                        "    0;JMP\n"   \
                        "(ISNOTLT_%d)\n"\
                        "    D=0\n"     \
                        "    @LTEND_%d\n"\
                        "    0;JMP\n"   \
                        "(LTEND_%d)\n"\
                        ENDLOGIC


/* Helper functions for arithmetic and logic commands */
void write_add(CodeWriter *writer) {
    string_array_push(
        writer->lines,
        POP_TWO_VALS
        "    D=D+M\n"
        PUSHBINARY
    );
}


void write_sub(CodeWriter *writer) {
    string_array_push(
        writer->lines,
        POP_TWO_VALS
        "    D=M-D\n"
        PUSHBINARY
    );
}


void write_neg(CodeWriter *writer) {
    string_array_push(
        writer->lines,
        POP_ONE_VAL
        "    D=-M\n"
        "    M=D\n"
    );
}


void write_eq(CodeWriter *writer) {
    char *str;
    asprintf(
        &str,
        EQ,
        writer->jump_counter,
        writer->jump_counter,
        writer->jump_counter,
        writer->jump_counter,
        writer->jump_counter,
        writer->jump_counter,
        writer->jump_counter
    );
    writer->jump_counter += 1;
    string_array_push(writer->lines, str);
}


void write_gt(CodeWriter *writer) {
    char *str;
    asprintf(
        &str,
        GT,
        writer->jump_counter,
        writer->jump_counter,
        writer->jump_counter,
        writer->jump_counter,
        writer->jump_counter,
        writer->jump_counter,
        writer->jump_counter
    );
    writer->jump_counter += 1;
    string_array_push(writer->lines, str);
}


void write_lt(CodeWriter *writer) {
    char *str;
    asprintf(
        &str,
        LT,
        writer->jump_counter,
        writer->jump_counter,
        writer->jump_counter,
        writer->jump_counter,
        writer->jump_counter,
        writer->jump_counter,
        writer->jump_counter
    );
    writer->jump_counter += 1;
    string_array_push(writer->lines, str);
}


void write_and(CodeWriter *writer) {
    string_array_push(
        writer->lines,
        POP_TWO_VALS
        "    D=D&M\n"
        PUSHBINARY
    );
}


void write_or(CodeWriter *writer) {
    string_array_push(
        writer->lines,
        POP_TWO_VALS
        "    D=D|M\n"
        PUSHBINARY
    );
}


void write_not(CodeWriter *writer) {
    string_array_push(
        writer->lines,
        POP_ONE_VAL
        "    D=!M\n"
        "    M=D\n"
    );
}


/* "Templates" used by memory access helper functions to make them more DRY */
/* Start of template for push constant */
#define PUSH            "    @SP\n"     \
                        "    A=M\n"     \
                        "    M=D\n"     \
                        "    @SP\n"     \
                        "    M=M+1\n"
/* End of template for push constant */

/* Start of template for push LOCAL, ARG, THIS, or THAT */
#define PUSH_LCL_ARG_TT "    @%s\n"     \
                        "    D=M\n"     \
                        "    @%d\n"     \
                        "    A=D+A\n"   \
                        "    D=M\n"     \
                        "    @SP\n"     \
                        "    A=M\n"     \
                        "    M=D\n"     \
                        "    @SP\n"     \
                        "    M=M+1\n"
/* End of template for push LOCAL, ARG, THIS, or THAT */

/* Start of template for pop LOCAL, ARG, THIS, or THAT */
#define POP_LCL_ARG_TT  "    @%s\n"     \
                        "    D=M\n"     \
                        "    @%d\n"     \
                        "    D=D+A\n"   \
                        "    @R13\n"    \
                        "    M=D\n"     \
                        "    @SP\n"     \
                        "    AM=M-1\n"  \
                        "    D=M\n"     \
                        "    @R13\n"    \
                        "    A=M\n"     \
                        "    M=D\n"
/* End of template for pop LOCAL, ARG, THIS, or THAT */

/* Start of template for push pointer / temp */
#define PUSH_PTR_TEMP   "    @%d\n"     \
                        "    D=M\n"     \
                        "    @SP\n"     \
                        "    A=M\n"     \
                        "    M=D\n"     \
                        "    @SP\n"     \
                        "    M=M+1\n"
/* End of template for push pointer / temp */

/* Note that these are exactly the same as push/pull pointer temp 
except for one line, but I decided it's not worth the effort to 
build them up from smaller constants, the code would be more confusing to read
without really saving much work */
/* Start of template for pop pointer / temp */
#define POP_PTR_TEMP    "    @SP\n"     \
                        "    AM=M-1\n"  \
                        "    D=M\n"     \
                        "    @%d\n"     \
                        "    M=D\n"
/* End of template for pop pointer / temp */

/* Start of template for push static */
#define PUSH_STATIC     "    @%s.%d\n"  \
                        "    D=M\n"     \
                        "    @SP\n"     \
                        "    A=M\n"     \
                        "    M=D\n"     \
                        "    @SP\n"     \
                        "    M=M+1\n"
/* End of template for push static */

/* Start of template for pop static */
#define POP_STATIC      "    @SP\n"     \
                        "    AM=M-1\n"  \
                        "    D=M\n"     \
                        "    @%s.%d\n"  \
                        "    M=D\n"
/* End of template for pop static */

/* Helper functions for memory access commands */
void write_push_constant(CodeWriter *writer, int constant) {
    char *str;
    asprintf(
        &str,
        "    @%d\n"
        "    D=A\n"
        PUSH,
        constant
    );
    string_array_push(writer->lines, str);
}


void write_push_local_arg_this_that(CodeWriter *writer, char* symbol, int index) {
    char *str;
    asprintf(
        &str,
        PUSH_LCL_ARG_TT,
        symbol,
        index
    );
    string_array_push(writer->lines, str);
}


void write_pop_local_arg_this_that(CodeWriter *writer, char* symbol, int index) {
    char *str;
    asprintf(
        &str,
        POP_LCL_ARG_TT,
        symbol,
        index
    );
    string_array_push(writer->lines, str);
}

void write_push_pointer_temp(CodeWriter *writer, int ram_address) {
    char *str;
    asprintf(
        &str,
        PUSH_PTR_TEMP,
        ram_address
    );
    string_array_push(writer->lines, str);
}


void write_pop_pointer_temp(CodeWriter *writer, int ram_address) {
    char *str;
    asprintf(
        &str,
        POP_PTR_TEMP,
        ram_address
    );
    string_array_push(writer->lines, str);
}


void write_push_static(CodeWriter *writer, char *stem, int index) {
    char *str;
    asprintf(
        &str,
        PUSH_STATIC,
        stem,
        index
    );
    string_array_push(writer->lines, str);
}


void write_pop_static(CodeWriter *writer, char *stem, int index) {
    char *str;
    asprintf(
        &str,
        POP_STATIC,
        stem,
        index
    );
    string_array_push(writer->lines, str);
}


char* vm_segment_name_to_asm_symbol(char *segment) {
    if (strcmp(segment, "local") == 0) {
        return "LCL";
    } else if (strcmp(segment, "argument") == 0) {
        return "ARG";
    } else if (strcmp(segment, "this") == 0) {
        return "THIS";
    } else if (strcmp(segment, "that") == 0) {
        return "THAT";
    } else {
        fprintf(
            stderr,
            "vm_segment_name_to_asm_symbol: unrecognized segment name: %s\n",
            segment
        );
        exit(EXIT_FAILURE);
    }
}


int pointer_temp_ram_address(char *segment, int index) {
    if (strcmp(segment, "pointer") == 0) {
        if ((index < 0) || (index > 1)) {
            fprintf(
                stderr,
                "pointer_temp_ram_address: when `segment` is 'pointer', "
                "`index` must be 0 or 1 but was: {%d}",
                index
            );
            exit(EXIT_FAILURE);
        }
        return 3 + index;
    } else if (strcmp(segment, "temp") == 0) {
        if ((index < 0) || (index > 7)) {
                fprintf(
                    stderr,
                    "pointer_temp_ram_address: when `segment` is 'temp', "
                    "`index` must be int in range 0-7 but was: %d",
                    index
                );
                exit(EXIT_FAILURE);
            }
        return 5 + index;
    } else {
        fprintf(
            stderr,
            "pointer_temp_ram_address: unrecognized segment: %s",
            segment
        );
        exit(EXIT_FAILURE);
    }
}


/* ---- CodeWriter public interface ---- */
/* new / free CodeWriter */
CodeWriter* new_code_writer() {
    CodeWriter *writer = malloc(sizeof(CodeWriter));
    if (! writer) {
        fprintf(
            stderr,
            "new_code_writer: failed to allocate CodeWriter pointer:\n%s\n",
            strerror(errno)
        );
        exit(EXIT_FAILURE);
    }
    StringArray* arr = new_string_array();
    writer->lines = arr;
    writer->jump_counter = 0;
    writer->return_addr_counter = 0;
    writer->current_filename = "null";
    writer->current_function_name = "null";
    return writer;
}


void writer_set_filename(CodeWriter *writer, char *filename) {
    writer->current_filename = filename;
}


void free_code_writer(CodeWriter *writer) {
    free_string_array(writer->lines);
    free(writer);
}


/* Main function that writes arithmetic + logic commands */
void write_arithmetic(CodeWriter *writer, char* command) {
    if (strcmp(command, "add") == 0) {
        write_add(writer);
    } else if (strcmp(command, "sub") == 0 ) {
        write_sub(writer);
    } else if (strcmp(command, "neg") == 0 ) {
        write_neg(writer);
    } else if (strcmp(command, "eq") == 0 ) {
        write_eq(writer);
    } else if (strcmp(command, "gt") == 0 ) {
        write_gt(writer);
    } else if (strcmp(command, "lt") == 0) {
        write_lt(writer);
    } else if (strcmp(command, "and") == 0) {
        write_and(writer);
    } else if (strcmp(command, "or") == 0) {
        write_or(writer);
    } else if (strcmp(command, "not") == 0) {
        write_not(writer);
    }
}


/* Main function for memory access commands */
void write_push_pop(CodeWriter *writer, CommandType command_type, char* segment, int index) {
    switch (command_type) {
        case C_PUSH:
            if (strcmp(segment, "constant") == 0) {
                write_push_constant(writer, index);
            } else if (
                (strcmp(segment, "local") == 0) ||
                (strcmp(segment, "argument") == 0) ||
                (strcmp(segment, "this") == 0) ||
                (strcmp(segment, "that") == 0)
            ) {
                char *symbol = vm_segment_name_to_asm_symbol(segment);
                write_push_local_arg_this_that(writer, symbol, index);
            } else if (
                (strcmp(segment, "pointer") == 0) ||
                (strcmp(segment, "temp") == 0)
            ) {
                int ram_address = pointer_temp_ram_address(segment, index);
                write_push_pointer_temp(writer, ram_address);
            } else if (
                (strcmp(segment, "static") == 0)
            ) {
                char *filename_dup = strdup(writer->current_filename);
                char *stem = strtok(
                    filename_dup, "."
                );
                write_push_static(writer, stem, index);
                free(filename_dup);
            } else {
                fprintf(
                    stderr,
                    "write_push_pop: unrecognized segment: %s\n",
                    segment
                );
                exit(EXIT_FAILURE);
            }
            break;  // needed for switch
        case C_POP:
            if (
                (strcmp(segment, "local") == 0) ||
                (strcmp(segment, "argument") == 0) ||
                (strcmp(segment, "this") == 0) ||
                (strcmp(segment, "that") == 0)
            ) {
                char *symbol = vm_segment_name_to_asm_symbol(segment);
                write_pop_local_arg_this_that(writer, symbol, index);
            } else if (
                (strcmp(segment, "pointer") == 0) ||
                (strcmp(segment, "temp") == 0)
            ) {
                int ram_address = pointer_temp_ram_address(segment, index);
                write_pop_pointer_temp(writer, ram_address);
            } else if (
                (strcmp(segment, "static") == 0)
            ) {
                char *filename_dup = strdup(writer->current_filename);
                char *stem = strtok(
                    filename_dup, "."
                );
                write_pop_static(writer, stem, index);
                free(filename_dup);
            } else {
                fprintf(
                    stderr,
                    "write_push_pop: unrecognized segment: %s\n",
                    segment
                );
                exit(EXIT_FAILURE);
            }
            break;  // needed for switch
    }
}


void write_label(CodeWriter *writer, char *label) {
    char *str;
    asprintf(
        &str,
        "(%s$%s)\n",
        writer->current_function_name,
        label
    );
    string_array_push(writer->lines, str);
}


void write_goto(CodeWriter *writer, char* label) {
    char *str;
    asprintf(
        &str,
        "    @%s$%s\n"
        "    0;JMP\n",
        writer->current_function_name,
        label
    );
    string_array_push(writer->lines, str);
}


void write_if(CodeWriter *writer, char* label) {
    char *str;
    asprintf(
         &str,
        "    @SP\n"
        "    M=M-1\n"
        "    A=M\n"
        "    D=M\n"
        "    @%s$%s\n"
        "    D;JNE\n",
        writer->current_function_name,
        label
     );
     string_array_push(writer->lines, str);
}


#define PUSH_ARG    "    @SP\n"     \
                    "    A=M\n"     \
                    "    M=0\n"     \
                    "    @SP\n"     \
                    "    M=M+1\n"


void write_function(CodeWriter *writer, char* function_name, int num_args) {
    writer->current_function_name = function_name;
    char *str;
    asprintf(
        &str,
        "(%s)\n",
        function_name
    );
    string_array_push(writer->lines, str);

    /* As the callee, we assume the top of the global stack already has
    * the start of our frame: the args and the saved state of the calling function,
    * and now the stack pointer is just above those things, where the LCL (local)
    * variables will go. So we can simply loop in our assembly generation, as follows: 
    */
    for (int i = 0; i < num_args; i++) {
        string_array_push(writer->lines, PUSH_ARG);
    }
}


#define RETURN1     "    @LCL\n"    \
                    "    D=M\n"     \
                    "    @R13\n"    \
                    "    M=D\n"     \
                    "    @5\n"      \
                    "    A=D-A\n"   \
                    "    D=M\n"     \
                    "    @R14\n"    \
                    "    M=D\n"     \
                    "    @SP\n"     \
                    "    A=M-1\n"   \
                    "    D=M\n"     \
                    "    @ARG\n"    \
                    "    A=M\n"     \
                    "    M=D\n"     \
                    "    D=A\n"     \
                    "    @SP\n"     \
                    "    M=D+1\n"

#define RETURN2     "    @R13\n"    \
                    "    D=M\n"     \
                    "    @%d\n"     \
                    "    A=D-A\n"   \
                    "    D=M\n"     \
                    "    @%s\n"     \
                    "    M=D\n"


char *POINTERS[4] = {
    "THAT", "THIS", "ARG", "LCL"
};


void write_return(CodeWriter *writer) {
    string_array_push(writer->lines, RETURN1);

    for (int ind = 1; ind < 5; ind++) {
        char *str;
        asprintf(&str, RETURN2, ind, POINTERS[ind-1]);
        string_array_push(writer->lines, str);
    }

    string_array_push(
        writer->lines,
        "    @R14\n"
        "    A=M\n"
        "    0;JMP\n"
    );
}


/* "templates" for assembly to emit for  VM call command */
#define PUSH_PTR    "    D=M\n"                     \
                    "    @SP\n"                     \
                    "    A=M\n"                     \
                    "    M=D\n"                     \
                    "    @SP\n"                     \
                    "    M=M+1\n"


#define CALL        "    @%s$return_address_%d\n"   \
                    "    D=A\n"                     \
                    "    @SP\n"                     \
                    "    A=M\n"                     \
                    "    M=D\n"                     \
                    "    @SP\n"                     \
                    "    M=M+1\n"                   \
                    "    @LCL\n"                    \
                    PUSH_PTR                        \
                    "    @ARG\n"                    \
                    PUSH_PTR                        \
                    "    @THIS\n"                   \
                    PUSH_PTR                        \
                    "    @THAT\n"                   \
                    PUSH_PTR                        \
                    "    @SP\n"                     \
                    "    D=M\n"                     \
                    "    @%d\n"                     \
                    "    D=D-A\n"                   \
                    "    @5\n"                      \
                    "    D=D-A\n"                   \
                    "    @ARG\n"                    \
                    "    M=D\n"                     \
                    "    @SP\n"                     \
                    "    D=M\n"                     \
                    "    @LCL\n"                    \
                    "    M=D\n"                     \
                    "    @%s\n"                     \
                    "    0;JMP\n"                   \
                    "(%s$return_address_%d)\n"


void write_call(CodeWriter *writer, char *function_name, int num_args) {
    char *str;
    asprintf(
        &str,
        CALL,
        writer->current_function_name,
        writer->return_addr_counter,
        num_args,
        function_name,
        writer->current_function_name,
        writer->return_addr_counter
    );
    string_array_push(writer->lines, str);

    writer->return_addr_counter++;
}


/* template assembly to emit for `write_init` -- boilerplate code */
#define INIT        "// bootstrap code\n"   \
                    "// SP = 256\n"         \
                    "    @256\n"            \
                    "    D=A\n"             \
                    "    @SP\n"             \
                    "    M=D\n"             \
                    "// call Sys.init\n"    \


void write_init(CodeWriter *writer) {
    string_array_push(writer->lines, INIT);
    // we need to call `Sys.init` after setting the stack pointer to 256
    write_call(writer, "Sys.init", 0);
}


/* Helper to write a comment */
void write_comment(CodeWriter *writer, const char *comment) {
    char *str;
    asprintf(
        &str,
        "// %s\n",
        comment
    );
    string_array_push(writer->lines, str);
}


// (I gave up on totally separating these file-level strings from the public-interface)
/* Template to write end of assembly program */
#define END     "(END)\n"       \
                "    @END\n"    \
                "    0;JMP\n"


/* Helper to write end of assembly program */
void write_end(CodeWriter *writer) {
    char *str;
    asprintf(
        &str,
        END
    );
    string_array_push(writer->lines, str);
}