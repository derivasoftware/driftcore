// outline: a second fixture language of driftcore's tests (DS-986), a slice of driftspec's grammar whose error
// recovery wraps two misspelt openers of closed blocks in one error, as driftspec's does since its modules take
// attributes (DS-26). sketch's recovery splits them, so the restart of a declaration inside one error is tested here.
module.exports = grammar({
  name: 'outline',
  extras: $ => [/\s/],
  word: $ => $.name,
  rules: {
    source_file: $ => repeat($.package),
    package: $ => seq('package', field('name', $.name), '{', repeat($.module), '}'),
    module: $ => seq('module', field('name', $.name), '{', repeat(choice($.field, $.class, $.attribute)), '}'),
    class: $ => seq('class', field('name', $.name), optional(field('body', $.class_body))),
    class_body: $ => seq('{', repeat(choice($.field, $.method, $.attribute)), '}'),
    method: $ => prec.right(seq(field('visibility', $.visibility), field('name', $.member_name), $.parameters,
      optional(seq('->', field('returns', $.name))), optional(field('body', $.member_body)))),
    attribute: $ => seq(field('visibility', $.visibility), field('name', $.member_name), ':', field('type', $.name),
      optional(field('body', $.member_body))),
    member_body: $ => seq('{', repeat($.field), '}'),
    parameters: $ => seq('(', ')'),
    field: $ => seq(field('key', $.name), ':', optional(field('value', $.line_text))),
    line_text: $ => token(prec(-1, /[^\n]+/)),
    visibility: $ => choice('+', '-'),
    member_name: $ => $.name,
    name: $ => /[A-Za-z_][A-Za-z0-9_]*/,
  },
});
