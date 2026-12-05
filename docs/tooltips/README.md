# Tooltips

The text of DJV's tooltips, one file per page of the documentation. They are
compiled into DJV, so a change here shows in the next build.

Each tooltip is a heading with its name, and the text under it:

```
## View/Frame

Frame the view to fit the image.
```

- The name says where the tooltip is used; change the text, not the name.
- Write in paragraphs. DJV wraps the text to fit, so a line can be as long
  as you like; a blank line starts a new paragraph.
- A list is lines starting with `* `, as `* Nearest: no smoothing.`
- `{0}` and `{1}` are filled in by DJV, such as a number or a name; keep
  them.
- Plain text only: no bold, italics or links.

How to write one:

- Sentences, with periods.
- What it does first, then how, if that needs saying.
- Short: the documentation has the rest.

The build checks the files. It stops, saying the file and the line, on an
entry with no text, a name used twice, or a name DJV does not use; a name
DJV asks for that no file has is reported against the code.
