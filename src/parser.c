#include <ctype.h>
#include <errno.h>
#include <regex.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>

#include "parser.h"


/* ---- helper functions used by Parser internally ------------------------------- */
/* 
helper to get symbol from A-command or C-command
*/
bool is_valid_function_name(char str[]) {
    regex_t regex; // struct that holds compiled regex
    int return_value; // for `regcomp` and `regexec`
    char error_message[100];

    /* 
    first char must be alpha or special; 
    subsequent chars can also be numeric
    */
    char *pattern = "^[a-zA-Z_.$:][a-zA-Z_.$:0-9]*$";

    return_value = regcomp(&regex, pattern, REG_EXTENDED);
    if (return_value != 0) {
        fprintf(stderr, "parser::get_symbol: could not compile regex\n");
        exit(1);
    }

    return_value = regexec(&regex, str, 0, NULL, 0);
    if (return_value == 0) {
        return true;
    } else if (return_value == REG_NOMATCH) {
        return false;
    } else {
        regerror(return_value, &regex, error_message, sizeof(error_message));
        fprintf(
            stderr,
            "Regex match failed: %s\n", 
            error_message
        );
        exit(1);
    }

    regfree(&regex);
}


/* ---- Parser public interface -------------------------------------------------- */
/**
 * @brief: make a new ParsedLine instance
 */
ParsedLine *new_parsed_line(
    CommandType command_type, const char* arg1, int arg2
) {
    ParsedLine *parsed_line = malloc(sizeof(ParsedLine));
    if (! parsed_line) {
        fprintf(
            stderr,
            "new_parsed_line: malloc error for ParsedLine"
        );
        exit(EXIT_FAILURE);
    }
    parsed_line->command_type = command_type;
    parsed_line->arg1 = strdup(arg1);
    parsed_line->arg2 = arg2;
    return parsed_line;
}


/**
 * @brief: free a ParsedLine instance
 */
void free_parsed_line(ParsedLine *parsed_line) {
    free(parsed_line->arg1);
    free(parsed_line);
}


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

    parser->current_line = NULL;
    parser->current_command = NULL;

    return parser;
}


/**
 * @brief: free a Parser instance
 */
void free_parser(Parser *parser) {
    free(parser->vm_file_path);
    if (parser->current_line != NULL) {
        free(parser->current_line);
    }
    if (parser->current_command != NULL) {
        free_parsed_line(parser->current_command);
    }
    
    fclose(parser->file_pointer);

    free(parser);
}


/**
 * @brief: returns true if Parser has more commands (lines)
 */
bool parser_has_more_commands(Parser *parser) {
    return (feof(parser->file_pointer) == 0) ? true : false;
}

#define MAX_CURRENT_LINE_LENGTH 512
#define MAX_WORDS 3

/**
 * @brief: advances Parser by one line
 * @param: parser
 * @return: bool
 */
bool parser_advance(Parser *parser) {
    // Start by freeing the last line we parsed.
    if (parser->current_line != NULL) {
        free(parser->current_line);
        parser->current_line = NULL;
    }
    if (parser->current_command != NULL) {
        free_parsed_line(parser->current_command);
        parser->current_command = NULL;
    }

    // If we're at EOF then return false
    // We need to do this here since we use `feof`, 
    // and `feof` is a lagging indicator
    if (! parser_has_more_commands(parser)) {
        return false;
    }

    char current_line[MAX_CURRENT_LINE_LENGTH];
    char *line_start_ptr;
    char *line_end_ptr;

    /* Iterate until a line that is not a comment and/or whitespace */
    while (
        (line_start_ptr = fgets(current_line, sizeof(current_line), parser->file_pointer))
    ) {
        parser->line_number++;

        line_end_ptr = strstr(line_start_ptr, "//");

        if (line_end_ptr) {
            // strip comment
            *line_end_ptr = '\0';
        }

        /* Remove leading whitespace*/
        while (*line_start_ptr != '\0' && isspace(*line_start_ptr)) line_start_ptr++;

        // if this was *just* a comment or whitespace, go to next line
        if (*line_start_ptr == '\0') continue;

        /* Remove trailing whitespace */
        line_end_ptr = line_start_ptr + strlen(line_start_ptr) - 1;
        while (line_end_ptr > line_start_ptr && isspace(*line_end_ptr)) line_end_ptr--;
        *(line_end_ptr + 1) = '\0';

        strcpy(current_line, line_start_ptr);
        break;
    }

    if (!line_start_ptr) return false;

    // dynamically allocate a copy that won't disappear when we return
    parser->current_line = strdup(current_line);

    char *words[MAX_WORDS];
    char *current_line_for_strtok = strdup(current_line);
    char *word = strtok(current_line_for_strtok, " ");
    words[0] = word;
    int num_words = 1;
    while ((word = strtok(NULL, " ")) != NULL) {
        if (word == NULL) break;
        words[num_words] = word;
        num_words += 1;
        if (num_words > MAX_WORDS) {
            fprintf(
                stderr,
                "parser_advance: VM command should have at most %d words but found more than %d:\n"
                "%s\n"
                "in line %d of file:\n%s\n",
                MAX_WORDS, MAX_WORDS,
                current_line,
                parser->line_number,
                parser->vm_file_path
            );
            exit(EXIT_FAILURE);
        }
    }

    char* verb = words[0];
    if (
        (strcmp(verb, "add") == 0)  || 
        (strcmp(verb, "sub") == 0)  || 
        (strcmp(verb, "neg") == 0)  ||
        (strcmp(verb, "eq") == 0)   ||
        (strcmp(verb, "gt") == 0)   ||
        (strcmp(verb, "lt") == 0)   ||
        (strcmp(verb, "and") == 0)  ||
        (strcmp(verb, "or") == 0)   ||
        (strcmp(verb, "not") == 0)
    ) {
        if (num_words > 1) {
            fprintf(
                stderr,
                "parser_advance: VM command '%s' should have no arguments but had %d:\n"
                "%s\n"
                "in line %d of file:\n%s\n",
                verb,
                num_words -1,
                current_line,
                parser->line_number,
                parser->vm_file_path
            );
            exit(EXIT_FAILURE);
        }
        // HACK: for C_ARITHMETIC commands we set `arg1` to the command itself
        parser->current_command = new_parsed_line(C_ARITHMETIC, verb, -1);
        return true;
    } else if (
        (strcmp(verb, "push") == 0) ||
        (strcmp(verb, "pop") == 0)
    ) {
        CommandType command_type;
        if (strcmp(verb, "push") == 0) {
            command_type = C_PUSH;
        } else if (strcmp(verb, "pop") == 0) {
            command_type = C_POP;
        }
        if (num_words != 3) {
            fprintf(
                stderr,
                "parser_advance: VM command '%s' should have two arguments but had %d:\n"
                "%s\n"
                "in line %d of file:\n%s\n",
                verb,
                num_words - 1,
                current_line,
                parser->line_number,
                parser->vm_file_path
            );
            exit(EXIT_FAILURE);
        }
        char* segment = words[1];
        int index = atoi(words[2]);
        parser->current_command = new_parsed_line(command_type, segment, index);
        return true;
    } else if (
        (strcmp(verb, "label") == 0) ||
        (strcmp(verb, "goto") == 0) || 
        (strcmp(verb, "if-goto") == 0)
    ) {
        if (num_words != 2) {
            fprintf(
                stderr,
                "parser_advance: VM command '%s' should have one argument but had %d:\n"
                "%s\n"
                "in line %d of file:\n%s\n",
                verb,
                num_words - 1,
                current_line,
                parser->line_number,
                parser->vm_file_path
            );
            exit(EXIT_FAILURE);
        }
        CommandType command_type;
        if (strcmp(verb, "label") == 0) {
            command_type = C_LABEL;
        } else if (strcmp(verb, "goto") == 0) {
            command_type = C_GOTO;
        } else if (strcmp(verb, "if-goto") == 0) {
            command_type = C_IF;
        }
        char *label = words[1];
        parser->current_command = new_parsed_line(command_type, label, -1);
        return true;

    } else if (strcmp(verb, "function") == 0) {
        if (num_words != 3) {
            fprintf(
                stderr,
                "parser_advance: VM command '%s' should have two arguments but had %d:\n"
                "%s\n"
                "in line %d of file:\n%s\n",
                verb,
                num_words - 1,
                current_line,
                parser->line_number,
                parser->vm_file_path
            );
            exit(EXIT_FAILURE);
        }
        CommandType command_type = C_FUNCTION;
        // FIXME: in Python we use re to test for valid label
        // I will need to first "split" with `strtok` on the period
        // and then run the second part, assumign we find it,
        // through `is_valid_function_name`
        char *function_name = words[1];
        if (! is_valid_function_name(function_name)) {
            fprintf(
                stderr,
                "parser_advance: Invalid function name '%s' in line %d of file:\n%s\n"
                "Full line:\n%s\n",
                function_name,
                parser->line_number,
                parser->vm_file_path,
                current_line
            );
            exit(EXIT_FAILURE);
        }
        int num_args = atoi(words[2]);
        parser->current_command = new_parsed_line(command_type, function_name, num_args);
        return true;
    } else if (strcmp(verb, "return") == 0) {
        if (num_words != 1) {
            fprintf(
                stderr,
                "parser_advance: VM command '%s' should have no arguments but had %d:\n"
                "%s\n"
                "in line %d of file:\n%s\n",
                verb,
                num_words - 1,
                current_line,
                parser->line_number,
                parser->vm_file_path
            );
            exit(EXIT_FAILURE);
        }
        CommandType command_type = C_RETURN;
        parser->current_command = new_parsed_line(command_type, "", -1);
        return true;
    } else {
        fprintf(
            stderr,
            "parser_advance: unrecognized VM command: %s",
            verb
        );
        exit(EXIT_FAILURE);
    }

    return false;
}
