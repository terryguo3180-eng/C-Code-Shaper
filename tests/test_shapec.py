import contextlib
import io
import sys
import unittest
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent.parent))

from shapec import CCodeShaper, Pattern, _auto_fit


def token_values(source: str) -> list[str]:
  return [token.value for token in CCodeShaper(source).toks]


def render(source: str, pattern: list[list[int]], fill: str = "_") -> str:
  result = CCodeShaper(source, fill).fit_pattern(Pattern(pattern), 100)
  if result is None:
    raise AssertionError("test pattern is too small")
  return result


class CommentStrippingTests(unittest.TestCase):
  def test_comment_markers_inside_literals_are_preserved(self):
    values = token_values('char *a = "http://x"; char *b = "a/*b*/c";\n')
    self.assertIn('"http://x"', values)
    self.assertIn('"a/*b*/c"', values)

  def test_block_comment_does_not_swallow_following_code(self):
    values = token_values("// see /* here\nint x = 1;\n/* */\nint y = 2;\n")
    self.assertIn("x", values)
    self.assertIn("y", values)

  def test_line_splicing_happens_before_comment_removal(self):
    values = token_values("// comment \\\nint x = 1;\nint y = 2;\n")
    self.assertNotIn("x", values)
    self.assertIn("y", values)


class PreprocessorTests(unittest.TestCase):
  def test_common_directives_and_null_directive(self):
    values = token_values("#undef FOO\n#error boom\n#warning hi\n#\nint x;\n")
    self.assertEqual(values[:4], ["#", "undef", "FOO", "#"])

  def test_function_like_macro_keeps_its_parenthesis(self):
    result = render(
      "#define ADD(x, y) ((x) + (y))\nint z = ADD(1, 2);\n",
      [[255] * 80 for _ in range(3)],
    )
    self.assertIn("#define ADD(x,y)", result)

  def test_function_like_macro_name_stays_attached_when_split(self):
    result = render(
      "#define FOO(x) x\nint y = FOO(1);\n",
      [[255] * 4 + [0] * 6, [255] * 10, [255] * 10],
    )
    joined = result.replace("\\\n", "")
    self.assertIn("#define FOO(x)", joined)
    self.assertNotIn("#define FOO (", joined)

  def test_object_like_macro_keeps_space_before_parenthesis(self):
    result = render("#define FOO (x)\n", [[255] * 80])
    self.assertIn("#define FOO (x)", result)

  def test_macro_name_and_replacement_are_separated(self):
    result = render(
      '#define FOO "abc"\nconst char *s = FOO;\n',
      [[255] * 80 for _ in range(3)],
    )
    self.assertIn('#define FOO "abc"', result)

  def test_code_is_not_placed_on_the_directive_line(self):
    result = render(
      "#define A 12\nint x = A;\nint y = A;\n",
      [[255] * 6 + [0] + [255] * 4, [255] * 11, [255] * 11],
    )
    first_line = result.splitlines()[0]
    self.assertTrue(first_line.startswith("#define A 12"))
    self.assertNotIn("int x", first_line)

  def test_define_string_is_not_split_with_a_stray_backslash(self):
    result = render(
      '#define S "abcdef"\nint x;\n',
      [[255] * 5 + [0] + [255] * 6, [255] * 12],
    )
    first_line = result.splitlines()[0]
    self.assertTrue(first_line.startswith("#define S"))
    self.assertNotIn("\\", first_line)

  def test_token_pasting_stays_together(self):
    result = render(
      "#define CAT(a,b) a ## b\nint x;\n",
      [[255] * 10 + [0] + [255] * 10, [255] * 21, [255] * 21, [255] * 21],
    )
    self.assertIn("##", result)

  def test_continuation_preserves_required_spacing(self):
    result = render(
      "#define FOO 1\nint x = FOO;\n",
      [[255] * 4 + [0] * 6, [255] * 10, [255] * 10, [255] * 10],
    )
    joined = result.replace("\\\n", "")
    self.assertIn("#define FOO", joined)


class LayoutTests(unittest.TestCase):
  def test_adjacent_operators_keep_their_separator(self):
    result = render(
      "int f(int a, int *p) { return a + +*p; }\n",
      [[255] * 80],
    )
    self.assertIn("a+ +*p", result)

  def test_slash_star_is_not_turned_into_a_comment(self):
    result = render(
      "int f(int a, int *p) { return a / *p; }\n",
      [[255] * 80],
    )
    self.assertIn("a/ *p", result)
    self.assertNotIn("a/*p", result)

  def test_compact_spacing(self):
    result = render("int x = 1;\n", [[255] * 80])
    self.assertIn("int x=1;", result)

  def test_comment_filler_is_sanitized(self):
    result = render("int x;\n", [[255] * 10 for _ in range(2)], fill="*/")
    self.assertNotIn("*/*", result)

  def test_empty_comment_filler_falls_back_to_default(self):
    result = render("int x;\n", [[255] * 10 for _ in range(2)], fill="")
    self.assertIn("/*_", result)

  def test_all_dark_image_fails_instead_of_looping(self):
    with (
      self.assertRaises(SystemExit),
      contextlib.redirect_stdout(io.StringIO())
    ):
      _auto_fit(
        CCodeShaper("int x;\n"), Pattern([[0] * 5 for _ in range(5)]), 100
      )

  def test_empty_source_shrinks_to_one_cell_without_crashing(self):
    with contextlib.redirect_stdout(io.StringIO()):
      result = _auto_fit(CCodeShaper(""), Pattern([[255]]), 100)
    self.assertIsInstance(result, str)

  def test_smooth_does_not_modify_the_original_grid(self):
    pattern = Pattern([[255, 0], [0, 255]])
    pattern.smooth(1)
    self.assertEqual([len(row) for row in pattern._grid], [2, 2])

  def test_scale_never_produces_an_empty_grid(self):
    pattern = Pattern([[255]])
    pattern.scale(0.001)
    self.assertEqual((len(pattern.grid), len(pattern.grid[0])), (1, 1))


if __name__ == "__main__":
  unittest.main()
