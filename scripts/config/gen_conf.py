config = open("../../astra.config")
astra_config = config.read()

def lexer(astra_config):
    def_lexemes = []
    cond_lexemes = []
    current_def_lexemes = ''
    current_cond_lexemes = ''
    cond_flag = 0;

    for i, char in enumerate(astra_config):
        if char != '=' and cond_flag == 0:
            current_cond_lexemes += char
        elif char != '\n' and cond_flag == 1:
            current_def_lexemes += char
        elif char == '\n':
            cond_flag = 0;
            def_lexemes.append(current_def_lexemes)
            cond_lexemes.append(current_cond_lexemes)
            current_cond_lexemes = current_def_lexemes = ''
        else:
            cond_flag = 1

        i += 1

    for i in range(len(cond_lexemes)):
        print(cond_lexemes[i])
        print(def_lexemes[i])

    return cond_lexemes, def_lexemes;

def create_config(astra_config):
    cond_lexemes, def_lexemes = lexer(astra_config)

    with open("../../kernel/include/os_config.h", "w", encoding="utf-8") as os_config:
        for i in range(len(cond_lexemes)):
            if cond_lexemes[i] == "HEAP_ALLOCATOR":
                os_config.write("#define OS_HEAP_"+def_lexemes[i].upper()+" 1"+"\n")
            elif cond_lexemes[i] == "OS_CONSOLE_USART":
                os_config.write("#define OS_CONSOLE_USART "+def_lexemes[i]+"\n")

create_config(astra_config)
