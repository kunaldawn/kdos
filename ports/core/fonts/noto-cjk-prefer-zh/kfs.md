## About

A fontconfig rule that draws Chinese characters in their Simplified Chinese shapes when the text names no
language. The session runs in `en_US.UTF-8`, so most text names none. The `lang-zh` group installs it.

## Notes

The file must stay numbered 64. That is after the rules for Latin faces, and before fontconfig's
`65-nonlatin.conf`, which names the Korean face first. [noto-cjk](#port-noto-cjk)'s rule still decides
for text that names its language.
