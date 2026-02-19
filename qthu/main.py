from lexer import Lexer, Token


def read_program(filename: str) -> str:
    with open(filename, 'r') as file:
        content = file.read()
    return content


def print_tokens(tokens: list[Token]) -> None:
    for token in tokens:
        print(token.category, token.data)


def main():
    from sys import argv
    filename = argv[1] if len(argv) >= 2 else 'qthu.out'
    content = read_program(filename)
    lexer = Lexer(content)
    tokens = lexer.lex()
    print_tokens(tokens)


if __name__ == "__main__":
    main()
