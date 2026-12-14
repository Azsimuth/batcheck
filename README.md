# batcheck
batcheck - a simple c++ utility program for notifying i3 users when their battery drains below a certain percentage, with `i3` in mind. intentional use as background service initiated in the i3 config.

# requirements

A program to display the messages of `notify-send`, such as `dunst` for example.

# usage

inside `i3` config, in my case `~/.config/i3/config`:
```
#batcheck
exec --no-startup-id batcheck
```
