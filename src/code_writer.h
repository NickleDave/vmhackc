#ifndef CODEWRITER_H
#define CODEWRITER_H

#include "parser.h"
#include "string_array.h"


typedef struct {
    StringArray *lines;
    int jump_counter;
    int return_addr_counter;
    char *current_filename;
    char* current_function_name;
} CodeWriter;


CodeWriter* new_code_writer();
void writer_set_filename(CodeWriter* writer_ptr, char* filename);
void free_code_writer(CodeWriter* writer_ptr);
void write_arithmetic(CodeWriter* writer_ptr, char* command);
void write_push_pop(CodeWriter* writer_ptr, CommandType command_type, char* segment, int index);
void write_label(CodeWriter *writer, char* label);
void write_goto(CodeWriter *writer, char* label);
void write_if(CodeWriter *writer, char* label);
void write_function(CodeWriter *writer, char* function_name, int num_args);
void write_return(CodeWriter *writer);
void write_call(CodeWriter *writer, char *function_name, int num_args);
void write_init(CodeWriter *writer);
void write_comment(CodeWriter *writer, const char *comment);
void write_end(CodeWriter *writer);

#endif
