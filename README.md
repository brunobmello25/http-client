# HTTP Client (name tbd)

## Goals

This project is an HTTP client made in C, with the goal of eventually replacing my usage of [bruno](https://www.usebruno.com/) at my daily job. I'm also doing it for learning purposes on how to work on a desktop app that is cross platform and performant.

Currently it's using raylib at the **platform layer only**, because i couldn't be bothered to get a basic sdl boilerplate setup. Eventually I'll swap out this platform layer for a more native approach for each desired platform (x11/wayland for linux, win32 for windows, and who knows fucking what for mac)

## AI Usage Disclaimer

This project is *NOT* vibecoded. Each line of code was reflected on and typed by my own hands. However, AI *was used* as a reference on subjects that I don't undersand yet. For example, how utf8 and text glyphs work.
