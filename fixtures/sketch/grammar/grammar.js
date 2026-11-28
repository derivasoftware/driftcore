// sketch: a language of driftcore's own tests (DS-646), small on purpose. Groups nest, a box names its bases and holds
// entries and tags; what the core reads of a language (its tree, its fields, where a syntax error sits) is all in it.
//   group shop {
//     box Till : Base, Other {
//       title: what is written to the end of the line
//       @tag till
//     }
//   }
module.exports = grammar({
  name: 'sketch',
  extras: $ => [/\s/, $.comment],
  word: $ => $.identifier,
  rules: {
    source_file: $ => repeat($.group),
    group: $ => seq('group', field('name', $.identifier), '{', repeat(choice($.group, $.box, $.tag, $.entry)), '}'),
    box: $ => seq('box', field('name', $.identifier), optional(seq(':', field('base', $.identifier), repeat(seq(',', field('base', $.identifier))))), $.box_body),
    box_body: $ => seq('{', repeat(choice($.entry, $.tag)), '}'),
    tag: $ => seq('@', field('kind', $.identifier), field('value', $.identifier)),
    entry: $ => seq(field('key', $.identifier), ':', field('text', $.text)),
    text: $ => token(prec(-1, /[^\n]+/)),
    identifier: $ => /[A-Za-z_][A-Za-z0-9_]*/,
    comment: $ => token(seq('//', /[^\n]*/)),
  },
});
