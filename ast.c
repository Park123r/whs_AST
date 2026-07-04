#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_BUFFER 2000000 

char* read_file(const char* filename) {
    FILE* fp = fopen(filename, "r");
    if (!fp) {
        printf("파일을 열 수 없습니다: %s\n", filename);
        return NULL;
    }
    fseek(fp, 0, SEEK_END);
    long size = ftell(fp);
    fseek(fp, 0, SEEK_SET);

    char* buffer = (char*)malloc(size + 1);
    if (buffer) {
        fread(buffer, 1, size, fp);
        buffer[size] = '\0';
    }
    fclose(fp);
    return buffer;
}

void extract_value_within(const char* start, const char* limit, const char* key, char* result) {
    char target[64];
    sprintf(target, "\"%s\":", key);
    char* pos = strstr(start, target);
    
    if (pos && pos < limit) {
        pos += strlen(target);
        while (*pos == ' ' || *pos == '"' || *pos == '[' || *pos == '\n' || *pos == '\r') pos++;
        int i = 0;
        while (*pos != '"' && *pos != ',' && *pos != ']' && *pos != '}' && *pos != '\n' && *pos != '\r') {
            result[i++] = *pos++;
        }
        result[i] = '\0';
    } else {
        strcpy(result, "Unknown");
    }
}

int main() {
    char* json_data = read_file("ast.json");
    if (!json_data) return 1;

    int function_count = 0;
    char* ptr = json_data;

    printf("ast.json 분석 결과\n");

    while ((ptr = strstr(ptr, "\"_nodetype\": \"FuncDef\"")) != NULL) {
        function_count++;

        char* next_func = strstr(ptr + 1, "\"_nodetype\": \"FuncDef\"");
        char* current_func_limit = next_func ? next_func : (json_data + strlen(json_data));

        char func_name[128] = {0};
        char return_type[128] = {0};

        extract_value_within(ptr, current_func_limit, "name", func_name);
        
        extract_value_within(ptr, current_func_limit, "names", return_type);

        printf("\n(함수 %d) 이름: %s\n", function_count, func_name);
        printf("- 리턴 타입: %s\n", return_type);

        printf("- 파라미터 정보: ");
        char* param_list_start = strstr(ptr, "\"_nodetype\": \"ParamList\"");
        int param_exist = 0;

        if (param_list_start && param_list_start < current_func_limit) {
            char* inner_ptr = param_list_start;
            
            while ((inner_ptr = strstr(inner_ptr + 1, "\"_nodetype\": \"Decl\"")) != NULL && inner_ptr < current_func_limit) {
                char p_name[64] = {0,};
                char p_type[64] = {0,};
                char* next_decl = strstr(inner_ptr + 1, "\"_nodetype\": \"Decl\"");
                char* decl_limit = (next_decl && next_decl < current_func_limit) ? next_decl : current_func_limit;

                extract_value_within(inner_ptr, decl_limit, "name", p_name);
                extract_value_within(inner_ptr, decl_limit, "names", p_type);

                if (strcmp(p_type, "void") == 0 && strcmp(p_name, "null") == 0) {
                    break;
                }

                if (param_exist) printf(", ");
                printf("%s %s", p_type, p_name);
                param_exist = 1;
            }
        }
        if (!param_exist) printf("파라미터 없음");
        printf("\n");

        int if_count = 0;
        char* if_search_ptr = ptr;
        while ((if_search_ptr = strstr(if_search_ptr + 1, "\"_nodetype\": \"If\"")) != NULL && if_search_ptr < current_func_limit) {
            if_count++;
        }
        printf("- 내부 if 조건문 개수: %d개\n", if_count);
        printf("--------------------------------------------------\n");

        ptr += 1; 
    }

    printf("\n==================================================\n");
    printf("- 총 함수 개수: %d개\n", function_count);
    printf("==================================================\n");

    free(json_data);
    return 0;
}