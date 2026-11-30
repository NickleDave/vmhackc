#define _GNU_SOURCE  // for asprintf

#include <errno.h>

#include "code_writer.h"
#include "parser.h"
#include "string_array.h"


/* ---- CodeWriter helper functions that emit assembly snippets --------------------- */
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
                        "    @EQUALAND_%d\n"\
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
                        "    @EQUALEND_%d\n"\
                        "    0;JMP\n"   \
                        "(ISNOTGT_%d)\n"\
                        "    D=0\n"     \
                        "    @EQUALEND_%d\n"\
                        "    0;JMP\n"   \
                        "(EQUALEND_%d)\n"\
                        ENDLOGIC

#define LT              STARTLOGIC      \
                        "    @ISLT_%d\n"\
                        "    D;JLT\n"   \
                        "    @ISNOTLT_%d\n"\
                        "    0;JMP\n"   \
                        "(ISLT_%d)\n"   \
                        "    D=-1\n"    \
                        "    @EQUALEND_%d\n"\
                        "    0;JMP\n"   \
                        "(ISNOTLT_%d)\n"\
                        "    D=0\n"     \
                        "    @EQUALEND_%d\n"\
                        "    0;JMP\n"   \
                        "(EQUALEND_%d)\n"\
                        ENDLOGIC


/* Arithmetic and logic commands */
void write_add(CodeWriter* writer_ptr) {
    string_array_push(
        writer_ptr->lines,
        POP_TWO_VALS
        "    D=D+M\n"
        PUSHBINARY
    );
}


void write_sub(CodeWriter* writer_ptr) {
    string_array_push(
        writer_ptr->lines,
        POP_TWO_VALS
        "    D=M-D\n"
        PUSHBINARY
    );
}


void write_neg(CodeWriter* writer_ptr) {
    string_array_push(
        writer_ptr->lines,
        POP_ONE_VAL
        "    D=-M\n"
        "    M=D\n"
    );
}


void write_eq(CodeWriter* writer_ptr) {
    char* str = sprintf(
        STARTLOGIC
        "    @ISEQUAL_%d\n"
        "    D;JEQ\n"
        "    @ISNOTEQUAL_%d\n",
        "    0;JMP\n"
        "(ISEQUAL_%s)\n"
        "    D=-1\n"
        "    @EQUALEND_%d\n"
        "    0;JMP\n"
        "(ISNOTEQUAL_%d)\n"
        "    D=0\n"
        "    @EQUALAND_%d\n"
        "    0;JMP\n"
        "(EQUALEND_%d)\n"
        ENDLOGIC,
        writer_ptr->jump_counter,
        writer_ptr->jump_counter,
        writer_ptr->jump_counter,
        writer_ptr->jump_counter,
        writer_ptr->jump_counter
    );
    writer_ptr->jump_counter += 1;
    string_array_push(writer_ptr->lines, str);
}


void write_gt(CodeWriter* writer_ptr) {
    char* str = sprintf(
        STARTLOGIC
        "    @ISGT_%d\n"
        "    D;JGT\n"
        "    @ISNOTGT_%d\n",
        "    0;JMP\n"
        "(ISGT_%d)\n"
        "    D=-1\n"
        "    @EQUALEND_%d\n"
        "    0;JMP\n"
        "(ISNOTGT_%d)\n"
        "    D=0\n"
        "    @EQUALEND_%d\n"
        "    0;JMP\n"
        "(EQUALEND_%d)\n"
        ENDLOGIC,
        writer_ptr->jump_counter,
        writer_ptr->jump_counter,
        writer_ptr->jump_counter,
        writer_ptr->jump_counter,
        writer_ptr->jump_counter
    );
    writer_ptr->jump_counter += 1;
    string_array_push(writer_ptr->lines, str);
}


void write_lt(CodeWriter* writer_ptr) {
    char* str = sprintf(
        STARTLOGIC
        "    @ISLT_%d\n"
        "    D;JLT\n"
        "    @ISNOTLT_%d\n",
        "    0;JMP\n"
        "(ISLT_%d)\n"
        "    D=-1\n"
        "    @EQUALEND_%d\n"
        "    0;JMP\n"
        "(ISNOTLT_%d)\n"
        "    D=0\n"
        "    @EQUALEND_%d\n"
        "    0;JMP\n"
        "(EQUALEND_%d)\n"
        ENDLOGIC,
        writer_ptr->jump_counter,
        writer_ptr->jump_counter,
        writer_ptr->jump_counter,
        writer_ptr->jump_counter,
        writer_ptr->jump_counter
    );
    writer_ptr->jump_counter += 1;
    string_array_push(writer_ptr->lines, str);
}


void write_and(CodeWriter* writer_ptr) {
    string_array_push(
        writer_ptr->lines,
        POP_TWO_VALS
        "    D=M&D\n"
        PUSHBINARY
    );
}


void write_or(CodeWriter* writer_ptr) {
    string_array_push(
        writer_ptr->lines,
        POP_TWO_VALS
        "    D=M|D\n"
        PUSHBINARY
    );
}


void write_not(CodeWriter* writer_ptr) {
    string_array_push(
        writer_ptr->lines,
        POP_ONE_VAL
        "    D=!M\n"
        "    M=D\n"
    );
}


/* "Templates" used by memory access helper functions to make them more DRY */
#define PUSH            "    @SP\n"     \
                        "    A=M\n"     \
                        "    M=D\n"     \
                        "    @SP\n"     \
                        "    M=M+1\n"


/* Memory access commands */
void write_push_constant(CodeWriter* writer_ptr, int constant) {
    char* str = asprintf(
        "    @%d\n"
        "    D=A\n"
        PUSH,
        constant
    );
    string_array_push(writer_ptr->lines, str);
}

/* ---- CodeWriter public interface ---- */
/* new / free CodeWriter */
CodeWriter* new_code_writer() {
    CodeWriter* writer_ptr = malloc(sizeof(CodeWriter));
    if (! writer_ptr) {
        fprintf(
            "new_code_writer: failed to allocate CodeWriter pointer:\n%s\n",
            strerror(errno)
        );
        exit(EXIT_FAILURE);
    }
    StringArray* arr = new_string_array();
    writer_ptr->lines = arr;
    writer_ptr->jump_counter = 0;
    writer_ptr->return_addr_counter = 0;
    writer_ptr->current_function_name = NULL;
    return writer_ptr;
}


void free_code_writer(CodeWriter* writer_ptr) {
    free_string_array(writer_ptr->lines);
    free(writer_ptr);
}

// unclear if I need this? in the Python implementation I use `function_name`
// not `filename`, but I think filename is what they wanted us to use instead
void code_writer_set_file_name(CodeWriter* writer_ptr, const char* filename) {

}


void write_arithmetic(CodeWriter* writer_ptr, char* command) {
    if (strcmp(command, "add") == 0) {
        write_add(writer_ptr);
    } else if (strcmp(command, "sub") == 0 ) {
        write_sub(writer_ptr);
    } else if (strcmp(command, "neg") == 0 ) {
        write_neg(writer_ptr);
    } else if (strcmp(command, "eq") == 0 ) {
        write_eq(writer_ptr);
    } else if (strcmp(command, "gt") == 0 ) {
        write_gt(writer_ptr);
    } else if (strcmp(command, "lt") == 0) {
        write_lt(writer_ptr);
    } else if (strcmp(command, "and") == 0) {
        write_and(writer_ptr);
    } else if (strcmp(command, "or") == 0) {
        write_or(writer_ptr);
    } else if (strcmp(command, "not") == 0) {
        write_not(writer_ptr);
    }
}


void write_push_pop(CodeWriter* writer_ptr, CommandType command_type, char* segment, int index) {
    switch (command_type) {
        case C_PUSH:
            if (strcmp(segment, "constant")==0) {
                write_push_constant(writer_ptr, index);
            } else {
                fprintf(
                    stderr,
                    "write_push_pop: unrecognized segment: %s\n",
                    segment
                );
                exit(EXIT_FAILURE);
            }
        case C_POP:
            // do nothing
    }
}