// The licence and the terms of use, built into the .asi (2026-12-16, Nico): they travel with the mod also where
// LICENSE and docs/TERMS*.md were left out of a copy. Nothing reads them at run time; they are text in the file.
// build.sh compiles this file again when one of them changes (it reads the .incbin lines).
asm(".section .rdata,\"dr\"\n"
    ".globl g_licence_text\n"
    "g_licence_text:\n"
    ".ascii \"ExtendedShops licence copy esl-e2a5db7b4a28. Copyright (c) 2026 iMex6K. All rights reserved.\\n\\n\"\n"
    ".incbin \"LICENSE\"\n"
    ".ascii \"\\n\\n\"\n"
    ".incbin \"docs/TERMS.md\"\n"
    ".ascii \"\\n\\n\"\n"
    ".incbin \"docs/TERMS.de.md\"\n"
    ".byte 0\n"
    ".text\n");
