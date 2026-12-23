# Porting with Blood Anything

[Blood Anything](https://github.com/vincentkoc/blood-anything) (MIT, Vincent Koc) runs an original
function and its Blood port on the same inputs and shows the first input where they disagree. We use
it as a second check while porting from ShareX Canary. The golden fixtures still decide when a
binary is done.

It is a developer tool, not a dependency: nothing in `binaries/` or `pkg/` may need it, and its
source is not copied here.

## Install

It needs Node.js 24+, Clang, `rustc` for Rust originals, and our pinned `blood` on `PATH`. Use this
exact commit (v0.1.1 plus docs), outside the repository:

```sh
npm install --prefix ~/.local/share/blood-anything --ignore-scripts --omit=dev \
  "github:vincentkoc/blood-anything#65f6bd9a4d32838d967d7bcecc0e0450b42da6c4"
export PATH="$HOME/.local/share/blood-anything/node_modules/.bin:$PATH"
blood-anything doctor
```

## Check one function

Its Rust reader takes standalone files only. Copy the Canary function and its helpers, unchanged,
into a scratch `.rs` file, write the port as `pub fn port(...)`, then:

```sh
blood-anything bridge .ports/hash.rs hashes_match .ports/hash --cases .ports/cases.json --port .ports/port.blood
blood-anything record .ports/hash
blood-anything gate .ports/hash
```

- Arguments are `i32`, `i64`, `bool` and text; results may also be `usize`, or one `Option` or
  `Result` of those. Integers must fit in 32 bits, so file sizes do not fit.
- Choose the cases yourself: empty text, non-ASCII text, unusual spaces, and both sides of every
  limit. Random inputs rarely find those.
- `convert` can draft very small functions. At Canary `57405976` it drafted none of the 420 functions
  it found in `sharex-tools` and `sharex-core`, so expect to write the port by hand.

## Compare a whole program

`app record` saves the exit code, stdout and stderr of a command line program; `app replay` runs
another program on the same arguments and stdin and compares the bytes. This suits tools that print
their result, such as the hash checker. It does not compare files, folders or windows.

## Rules

- It runs the code it checks without a sandbox. Use it on our own code only.
- Keep its workspaces in `.ports/`, which git ignores. They hold the inputs you gave it.
- A pass covers the inputs it tried, nothing more. Put each case that found a bug in a Blood test.
- Move the commit above on purpose, after trying the new one. The project is days old.

## Traps it found

| Rust | Blood | Do this |
|---|---|---|
| `str::trim` removes all Unicode spaces | `std.text.trim` removes ASCII spaces only | Where Canary trims text people type or name, handle U+0085, U+00A0, U+3000 and the rest yourself |
