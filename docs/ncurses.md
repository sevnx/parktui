# Ncurses

This document regroups all the information about ncurses, including usage, best practices, etc.

## Processes

### Terminal size

Having the current terminal size at any point is important to be able to properly size elements.

We do a first check when we launch the game to display the error screen if the terminal size is too small.

Then on each game loop, on resize event, we update the terminal size. A resize implies that we need to rerender the entire screen to handle padding and new size.

Elements that need to keep up with the value of the terminal size are passed as pointers. For example,
the terminal error screen needs that information to be able to display the correct message and decide
if a normal screen should be displayed or not.

## Colors

We assume that the terminal supports colors. If it does not, we exit the program, as there is no sense in running the program without colors.

## Best practices

- Use `wnoutrefresh` instead of `wrefresh` to avoid flickering, and then use `doupdate` to update the screen.
- If a content is overriden, we don't need to clear beforehand.

## Known issues

- [x] The current handling of borders makes it so we need a +4 to fit all the content in the window.
- [ ] Other border widths have not been tested.
