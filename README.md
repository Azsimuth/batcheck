# batcheck
batcheck - a simple c++ utility program for notifying i3 users when their battery drains below a certain percentage, utilising `dunst`, with `i3` in mind. intentional use as background service initated in the i3 config.

# usage

inside `i3` config, in my case `~/.config/i3/config`:
```
#batcheck
exec --no-startup-id batcheck
```
