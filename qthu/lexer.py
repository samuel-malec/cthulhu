from enum import Enum
from dataclasses import dataclass
from typing import Optional


class TokenCategory(Enum):
    UNKNOWN = "unknown"
    COMMENT = "comment"
    KW_SUBR = "kw_subr"
    PUNCT_EOL = "punct_eol"
    PUNCT_COLON = "punct_colon"
    IDENT = "ident"
    ARROW = "arrow"
    BRACKET = "bracket"
    PUNCT_QUESTION = "punct_question"


@dataclass
class Location:
    line: int = 0
    col: int = 0
    byte: int = 0


@dataclass
class Token:
    category: TokenCategory
    location: Location
    data: str


class Lexer:
    def __init__(self, data: str):
        self.data = data
        self.ptr = 0
        self.loc = Location()
        self.cnow = TokenCategory.UNKNOWN
        self.tokens = []

    def peek(self) -> str:
        if self.ptr < len(self.data):
            return self.data[self.ptr]
        return ''

    def peek_str(self, length: int) -> str:
        return self.data[self.ptr:self.ptr + length]

    def shift(self, n: int = 1):
        self.ptr += n

    def empty(self) -> bool:
        return self.ptr >= len(self.data)

    def drop(self):
        consumed = self.data[:self.ptr]
        for c in consumed:
            if c == '\n':
                self.loc.line += 1
                self.loc.col = 0
            else:
                self.loc.col += 1

        self.loc.byte += self.ptr
        self.data = self.data[self.ptr:]
        self.ptr = 0

    def token_data(self) -> str:
        return self.data[:self.ptr]

    def push(self, cat: Optional[TokenCategory] = None):
        if cat is None:
            cat = self.cnow

        if self.ptr > 0:
            tok = Token(cat, Location(**vars(self.loc)), self.token_data())
            self.tokens.append(tok)
            self.drop()

        self.cnow = TokenCategory.UNKNOWN

    def start(self, cat: TokenCategory):
        self.cnow = cat

    def accept(self, text: str, cat: TokenCategory) -> bool:
        if self.peek_str(len(text)) == text:
            self.shift(len(text))
            self.push(cat)
            return True
        return False

    def accept_any(self, chars: str, cat: TokenCategory) -> bool:
        if self.peek() in chars:
            self.shift()
            self.push(cat)
            return True
        return False

    def peek_any(self, chars: str) -> bool:
        return self.peek() in chars

    def compatible(self, cat: TokenCategory, ch: str) -> bool:
        if cat == TokenCategory.COMMENT:
            return ch != '\n'
        if cat == TokenCategory.IDENT:
            return ch.isalnum() or ch == '_' or (
                ord(ch) >= 0x2070 and ord(ch) < 0x20A0
            )
        return False

    def next(self):
        if self.cnow != TokenCategory.UNKNOWN and \
           not self.empty() and self.compatible(self.cnow, self.peek()):
            return self.shift()
        else:
            self.push()

        if self.peek_any("\t\r "):
            self.shift()
            self.drop()
            return

        if self.peek().isalpha():
            self.start(TokenCategory.IDENT)
            return

        if self.accept_any("{}[]()", TokenCategory.BRACKET):
            return

        if self.accept("\n", TokenCategory.PUNCT_EOL):
            return

        if self.accept(":", TokenCategory.PUNCT_COLON):
            return

        if self.accept("?", TokenCategory.PUNCT_QUESTION):
            return

        if self.peek_str(1) == ";":
            self.start(TokenCategory.COMMENT)
            self.shift()
            return

        if self.accept("subr", TokenCategory.KW_SUBR):
            return

        if self.accept("→", TokenCategory.ARROW) or \
           self.accept("->", TokenCategory.ARROW):
            return

        raise ValueError(f"Unexpected character: {
                         repr(self.peek())} at {self.loc}")

    def lex(self) -> list[Token]:
        while not self.empty():
            self.next()
        return self.tokens


def tokenize(source: str) -> list[Token]:
    lexer = Lexer(source)
    return lexer.lex()
