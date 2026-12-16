from __future__ import annotations

import argparse
from collections import deque
from dataclasses import dataclass
from itertools import cycle
from typing import Iterable, Iterator

from PIL import Image
from pycparser import c_lexer


@dataclass
class Token:
  value: str
  preproc: str | None = None
  leading_space: bool = False
  starts_directive: bool = False
  macro_name: bool = False


_punctuator_pairs = frozenset({
  "/*", "//", "++", "--", "->", "<<", ">>", "<=", ">=", "==", "!=",
  "&&", "||", "+=", "-=", "*=", "/=", "%=", "&=", "|=", "^=",
})


def _needs_space(previous: Token | None, token: Token) -> bool:
  if previous is None:
    return False
  if previous.macro_name:
    # only an attached "(" makes a function-like macro; anything else starts
    # the replacement list and needs whitespace after the macro name
    return not (token.value == "(" and not token.leading_space)

  # keep two separate "#" tokens from becoming the token-pasting operator
  if previous.value == "#" and token.value.startswith("#"):
    return True

  left = previous.value[-1]
  right = token.value[0]
  if (left.isalnum() or left == "_") and (right.isalnum() or right == "_"):
    return True
  if previous.value in {"L", "u", "U", "u8"} and right in "\"'":
    return True
  if left + right in _punctuator_pairs:
    return True
  if (left.isdigit() and right == ".") or (left == "." and right.isdigit()):
    return True
  return False


def _splice_lines(source: str) -> str:
  source = source.replace("\r\n", "\n").replace("\r", "\n")
  return source.replace("\\\n", "")


def _literal_end(source: str, start: int) -> int | None:
  quote = source[start]
  index = start + 1
  while index < len(source):
    char = source[index]
    if char == "\\":
      index += 2
      continue
    if char == quote:
      return index
    if char == "\n":
      return None
    index += 1
  return None


def _strip_comments(source: str) -> str:
  result: list[str] = []
  index = 0
  length = len(source)

  while index < length:
    char = source[index]
    next_char = source[index + 1] if index + 1 < length else ""

    if char == "/" and next_char == "/":
      # a line comment: keep its newline so directive line numbers stay intact
      result.append("  ")
      index += 2
      while index < length and source[index] != "\n":
        result.append(" ")
        index += 1
    elif char == "/" and next_char == "*":
      result.append("  ")
      index += 2
      while index < length:
        if (
          source[index] == "*"
          and index + 1 < length
          and source[index + 1] == "/"
        ):
          result.append("  ")
          index += 2
          break
        result.append("\n" if source[index] == "\n" else " ")
        index += 1
    elif char in "\"'":
      end = _literal_end(source, index)
      if end is None:
        # a lone quote (eg in an #error message) is not a literal
        result.append(char)
        index += 1
      else:
        result.append(source[index:end + 1])
        index = end + 1
    else:
      result.append(char)
      index += 1

  return "".join(result)


def _sanitize_comment_fill(comment_fill: str) -> str:
  comment_fill = _strip_comments(comment_fill)
  comment_fill = comment_fill.replace("/*", "").replace("*/", "")
  comment_fill = "".join(comment_fill.split())
  return comment_fill or "_"


def _leading_spaces(row: list[str]) -> int:
  for index, char in enumerate(row):
    if char != " ":
      return index
  return len(row)


class _TokenCursor:
  def __init__(self, tokens: Iterable[Token]):
    self._tokens = iter(tokens)
    self._pending: deque[Token] = deque()

  def __iter__(self) -> Iterator[Token]:
    return self

  def __next__(self) -> Token:
    if self._pending:
      return self._pending.popleft()
    return next(self._tokens)

  def push_front(self, token: Token) -> None:
    self._pending.appendleft(token)

  def has_more(self) -> bool:
    if self._pending:
      return True
    try:
      self._pending.append(next(self._tokens))
    except StopIteration:
      return False
    return True


class CCodeShaper:
  def __init__(self, source: str, comment_fill: str = "_"):
    source = _splice_lines(source)
    source = _strip_comments(source)
    self.toks = self._lex_code(source)
    self.comment_fill = cycle(_sanitize_comment_fill(comment_fill))

  @staticmethod
  def _mark_preprocessed(tokens: list[Token], directive: str) -> None:
    for token in tokens:
      token.preproc = directive

  def _lex_fragment(self, source: str) -> list[Token]:
    tokens: list[Token] = []
    lexer = c_lexer.CLexer(
      lambda *_: None, lambda: None, lambda: None, lambda _: True,
    )
    lexer.input(source)

    previous_line: int | None = None
    previous_end: int | None = None
    while (token := lexer.token()):
      if previous_end is None:
        leading_space = token.column > 1
      elif token.lineno != previous_line:
        leading_space = True
      else:
        leading_space = token.column > previous_end + 1

      if (
        token.value == "#"
        and not leading_space
        and tokens
        and tokens[-1].value == "#"
      ):
        # the lexer returns "##" as two '#' tokens; keep them glued
        # together because C treats the pair as a single paste operator
        tokens[-1].value = "##"
      else:
        tokens.append(Token(token.value, leading_space=leading_space))
      previous_line = token.lineno
      previous_end = token.column + len(token.value) - 1

    return tokens

  def _lex_preproc_cmd(self, line: str) -> list[Token]:
    remainder = line.strip()[1:].lstrip()
    parts = remainder.split(None, 1)
    if not parts:
      # the null directive ("#" alone) is valid preprocessing
      return [Token("#", preproc="null", starts_directive=True)]

    directive = parts[0]
    args = parts[1] if len(parts) > 1 else ""
    tokens = [
      Token("#", preproc=directive, starts_directive=True),
      Token(directive, preproc=directive),
    ]
    if not args:
      return tokens

    if directive in {"define", "if", "elif", "pragma"}:
      # these arguments are ordinary C tokens
      argument_tokens = self._lex_fragment(args)
      self._mark_preprocessed(argument_tokens, directive)
      if argument_tokens:
        argument_tokens[0].leading_space = True
      if directive == "define" and argument_tokens:
        argument_tokens[0].macro_name = True
        if (
          len(argument_tokens) > 1
          and argument_tokens[1].value == "("
          and not argument_tokens[1].leading_space
        ):
          # a function-like macro must keep its name and "(" adjacent
          argument_tokens[0].value += "("
          argument_tokens[0].macro_name = False
          del argument_tokens[1]
      tokens.extend(argument_tokens)
    else:
      # includes, #ifdef, #undef, #error, ... are kept as one raw argument
      tokens.append(Token(args, preproc=directive, leading_space=True))
    return tokens

  def _lex_code(self, source: str) -> list[Token]:
    tokens: list[Token] = []

    for line in source.splitlines():
      if line.strip().startswith("#"):
        tokens.extend(self._lex_preproc_cmd(line))
        continue

      line_tokens = self._lex_fragment(line)
      if line_tokens:
        # a line break is whitespace too
        line_tokens[0].leading_space = True
      tokens.extend(line_tokens)

    return tokens

  @staticmethod
  def _build_segments(
    pattern: Pattern, threshold: int
  ) -> list[tuple[int, int, int]]:
    segments: list[tuple[int, int, int]] = []

    for row_index, row in enumerate(pattern.grid):
      bright_columns: list[int] = []
      for column, value in enumerate(row):
        if value >= threshold:
          bright_columns.extend((column * 2, column * 2 + 1))
      if not bright_columns:
        continue

      start = end = bright_columns[0]
      for column in bright_columns[1:]:
        if column == end + 1:
          end = column
          continue
        segments.append((row_index, start, end))
        start = end = column
      segments.append((row_index, start, end))

    return segments

  def fit_pattern(self, pat: Pattern, threshold: int = 100) -> str | None:
    if not pat.grid or not pat.grid[0]:
      return None if self.toks else ""

    rows = len(pat.grid)
    cols = len(pat.grid[0]) * 2
    grid = [[" "] * cols for _ in range(rows)]
    segments = self._build_segments(pat, threshold)
    tokens = _TokenCursor(self.toks)

    # state that spans all segments of one output line.
    comment_row = -1
    previous_row = -1
    row_has_preproc = False
    previous_token: Token | None = None
    last_token_end = -1
    # a backslash continuation removes a newline without inserting a space
    # this remembers a separator that the next line still has to provide
    pending_space = False

    for segment_index, (row_index, left, right) in enumerate(segments):
      row = grid[row_index]
      header_segment = (
        segment_index == 0 or segments[segment_index - 1][0] != row_index
      )
      trailer_segment = (
        segment_index == len(segments) - 1
        or segments[segment_index + 1][0] != row_index
      )

      if row_index != previous_row:
        previous_row = row_index
        row_has_preproc = False
        previous_token = None
        last_token_end = -1

      if comment_row == row_index:
        self._fill_with_comment(row, left, right - left + 1, trailer_segment)
        continue

      pos = left
      while pos <= right:
        remaining = right - pos + 1
        try:
          token = next(tokens)
        except StopIteration:
          self._fill_with_comment(row, pos, remaining, trailer_segment)
          break

        is_preproc = token.preproc is not None

        if token.starts_directive:
          # a directive must start at the beginning of a physical line
          if pos != left or not header_segment:
            tokens.push_front(token)
            self._fill_with_comment(row, pos, remaining, trailer_segment)
            break
        elif not is_preproc and row_has_preproc:
          # normal code may not follow a directive on the same line
          tokens.push_front(token)
          self._fill_with_comment(row, pos, remaining, trailer_segment)
          comment_row = row_index
          break

        need_space = (
          last_token_end >= 0
          and last_token_end + 1 == pos
          and _needs_space(previous_token, token)
        )
        if pending_space:
          if pos > 0:
            pending_space = False
          else:
            need_space = True
        space_len = 1 if need_space else 0
        token_len = space_len + len(token.value)
        is_string = token.value.startswith('"') and token.value.endswith('"')

        if token_len <= remaining:
          # defer a preprocessor token that exactly fills a trailer
          # segment, so following directive tokens can continue on the
          # next line with a backslash
          if is_preproc and token_len == remaining and trailer_segment:
            tokens.push_front(token)
            self._fill_rest(
              row, pos, remaining, trailer_segment, add_backslash=True
            )
            pending_space = need_space and remaining == 1
            break

          if need_space:
            row[pos] = " "
            pos += 1
          pos = self._place_token(token, row, pos)
          previous_token = token
          last_token_end = pos - 1
          pending_space = False
          if is_preproc:
            row_has_preproc = True
          continue

        # the token does not fit into the rest of this segment
        if (
          is_preproc
          and token.preproc == "define"
          and is_string
          and trailer_segment
        ):
          # split a macro string literal and continue via a backslash
          available = remaining - space_len - 1  # reserve one cell for '\'
          split = self._split_string_token(token, available)
          if split is not None:
            part1, part2 = split
            if need_space:
              row[pos] = " "
              pos += 1
            pos = self._place_token(part1, row, pos)
            previous_token = part1
            last_token_end = pos - 1
            row[pos] = "\\"
            tokens.push_front(part2)
            pending_space = False
            break

          tokens.push_front(token)
          self._fill_rest(
            row, pos, remaining, trailer_segment, add_backslash=True
          )
          pending_space = need_space and remaining == 1
          break

        if is_preproc:
          if trailer_segment:
            tokens.push_front(token)
            self._fill_rest(
              row, pos, remaining, trailer_segment, add_backslash=True
            )
            pending_space = need_space and remaining == 1
          else:
            tokens.push_front(token)
            self._fill_with_comment(row, pos, remaining, use_line_comment=False)
            pending_space = False
          break

        if is_string:
          available = remaining - space_len
          split = self._split_string_token(token, available)
          if split is not None:
            part1, part2 = split
            if need_space:
              row[pos] = " "
              pos += 1
            pos = self._place_token(part1, row, pos)
            previous_token = part1
            last_token_end = pos - 1
            leftover = right - pos + 1
            if leftover > 0:
              self._fill_with_comment(row, pos, leftover, trailer_segment)
            tokens.push_front(part2)
            pending_space = False
            break

        tokens.push_front(token)
        self._fill_with_comment(row, pos, remaining, trailer_segment)
        pending_space = False
        break

    if tokens.has_more():
      return None

    min_lspaces = min(_leading_spaces(row) for row in grid)
    return "\n".join(
      "".join(row).rstrip()[min_lspaces:]
      for row in grid
      if not all(char == " " for char in row)
    )

  def _fill_rest(
    self,
    row: list[str],
    pos: int,
    length: int,
    trailer: bool,
    add_backslash: bool,
  ) -> None:
    if length <= 0:
      return

    if add_backslash:
      self._fill_with_comment(row, pos, length - 1, use_line_comment=False)
      row[pos + length - 1] = "\\"
    else:
      self._fill_with_comment(row, pos, length, use_line_comment=trailer)

  def _fill_with_comment(
    self,
    row: list[str],
    start: int,
    length: int,
    use_line_comment: bool,
  ) -> None:
    if length <= 0:
      return

    # avoid turning a following "/*" into the start of a "//" comment
    if start > 0 and row[start - 1] == "/":
      row[start] = " "
      start += 1
      length -= 1
      if length <= 0:
        return

    if length >= 4:
      row[start:start + 2] = "/*"
      for offset in range(2, length - 2):
        row[start + offset] = next(self.comment_fill)
      row[start + length - 2:start + length] = "*/"
    elif length >= 2 and use_line_comment:
      row[start:start + 2] = "//"
      if length > 2:
        row[start + 2] = " "
    else:
      row[start:start + length] = " " * length

  def _place_token(self, token: Token, row: list[str], pos: int) -> int:
    row[pos:pos + len(token.value)] = token.value
    return pos + len(token.value)

  def _split_string_token(
    self,
    token: Token,
    remaining: int,
  ) -> tuple[Token, Token] | None:
    if remaining < 2:
      return None

    backslashes = 0
    for char in reversed(token.value[:remaining - 1]):
      if char != "\\":
        break
      backslashes += 1
    end_index = remaining - (2 if backslashes % 2 != 0 else 1)
    if end_index <= 0:
      return None

    part1 = Token(
      token.value[:end_index] + '"',
      preproc=token.preproc,
      leading_space=token.leading_space,
    )
    part2 = Token(
      '"' + token.value[end_index:],
      preproc=token.preproc,
    )
    return part1, part2


class Pattern:
  def __init__(self, grid: list[list[int]]):
    self._grid = [row[:] for row in grid]
    self.grid = [row[:] for row in grid]

  def scale(self, factor: float) -> None:
    if factor <= 0:
      raise ValueError("scale factor must be greater than 0")

    rows = max(1, round(len(self._grid) * factor))
    cols = max(1, round(len(self._grid[0]) * factor))
    max_y = len(self._grid) - 1
    max_x = len(self._grid[0]) - 1

    self.grid = []
    for i in range(rows):
      y = min(max_y, int(i / factor))
      row: list[int] = []
      for j in range(cols):
        x = min(max_x, int(j / factor))
        row.append(self._grid[y][x])
      self.grid.append(row)

  def smooth(self, radius: int = 1) -> None:
    if radius <= 0:
      return

    rows = len(self.grid)
    cols = len(self.grid[0]) if rows else 0
    padded = [[0] * (cols + 2 * radius) for _ in range(rows + 2 * radius)]
    for i, row in enumerate(self.grid):
      padded[i + radius][radius:radius + cols] = row

    area = (2 * radius + 1) ** 2
    smoothed = [[0] * cols for _ in range(rows)]
    for i in range(rows):
      for j in range(cols):
        total = 0
        for r in range(-radius, radius + 1):
          total += sum(padded[i + radius + r][j:j + 2 * radius + 1])
        smoothed[i][j] = total // area
    self.grid = smoothed

  def to_str(self, threshold: int = 100) -> str:
    string = ""
    for row in self.grid:
      for col in row:
        if col >= threshold:
          string += "##"
        else:
          string += "  "
      string += "\n"
    return string


def _count_bright_pixels(pattern: Pattern, threshold: int) -> int:
  return sum(
    1
    for row in pattern.grid
    for value in row
    if value >= threshold
  )


def _auto_fit(cshaper: CCodeShaper, pattern: Pattern, threshold: int) -> str:
  result = cshaper.fit_pattern(pattern, threshold)
  factor = 1.0

  if result is not None:
    # shrink while the code still fits, looking for a tighter fit
    shrink_index = 1.0
    while len(pattern.grid) > 1 or len(pattern.grid[0]) > 1:
      shrink_index += 0.01
      trial_factor = 1.0 / shrink_index
      pattern.scale(trial_factor)
      new_result = cshaper.fit_pattern(pattern, threshold)
      if new_result is None:
        break
      factor = trial_factor
      result = new_result
    print(f"scale: {factor:.2f}")
    return result

  bright_pixels = _count_bright_pixels(pattern, threshold)
  if bright_pixels == 0:
    print("image has no bright pixels above the threshold.")
    raise SystemExit(1)

  # estimate when the bright area could possibly hold the code, and stop
  # instead when the image shape can never fit
  code_length = (
    sum(len(token.value) for token in cshaper.toks) + len(cshaper.toks)
  )
  estimated_factor = (code_length / (2 * bright_pixels)) ** 0.5
  max_factor = max(10.0, 4.0 * estimated_factor + 4.0)
  max_attempts = 10000
  step = max(0.01, (max_factor - factor) / max_attempts)

  for _ in range(max_attempts):
    if factor >= max_factor:
      break
    factor = min(max_factor, factor + step)
    pattern.scale(factor)
    pattern.smooth(int(factor / 2))
    result = cshaper.fit_pattern(pattern, threshold)
    if result is not None:
      print(f"scale: {factor:.2f}")
      return result

  print("could not fit the code into the image")
  raise SystemExit(1)


def _parse_args() -> argparse.Namespace:
  argparser = argparse.ArgumentParser()
  argparser.add_argument("source", help="C source file")
  argparser.add_argument(
    "-i", dest="image", required=True, help="input image"
  )
  argparser.add_argument(
    "-o",
    dest="output",
    default="out.c",
    help="where to save the result (default out.c)",
  )
  argparser.add_argument(
    "-t",
    dest="threshold",
    type=int,
    default=100,
    help="brightness threshold (0-255, lower = darker, default 100)",
  )
  argparser.add_argument(
    "-s", dest="scale", type=float, help="manually scale the image"
  )
  argparser.add_argument(
    "-c",
    dest="comment_fill",
    default="_",
    help=f'Character(s) to fill comment areas with (defaults to "_")',
  )
  argparser.add_argument(
    "-f",
    dest="comment_file",
    help="Use text from a file as comment filler",
  )
  return argparser.parse_args()


def main() -> None:
  args = _parse_args()

  image = Image.open(args.image).convert("L")
  image_cols, image_rows = image.size
  grid = [
    [int(image.getpixel((x, y))) for x in range(image_cols)]  # type: ignore
    for y in range(image_rows)
  ]
  pattern = Pattern(grid)

  with open(args.source, encoding="utf-8") as source_file:
    source = source_file.read()
  if args.comment_file is not None:
    with open(args.comment_file, encoding="utf-8") as filler_file:
      comment_fill = filler_file.read()
  else:
    comment_fill = args.comment_fill

  cshaper = CCodeShaper(source, comment_fill)
  print(f"amount of tokens: {len(cshaper.toks)}")

  if args.scale is not None:
    if args.scale <= 0:
      raise SystemExit("scale must be greater than 0")
    pattern.scale(args.scale)
    result = cshaper.fit_pattern(pattern, args.threshold)
    if result is None:
      print("scale too small")
      raise SystemExit(1)
    print(f"scale: {args.scale:.2f}")
  else:
    result = _auto_fit(cshaper, pattern, args.threshold)

  with open(args.output, "w", encoding="utf-8") as output_file:
    output_file.write(result)


if __name__ == "__main__":
  main()
