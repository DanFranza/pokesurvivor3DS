const assert=require('node:assert/strict');const {strings}=require('../tools/cpp_strings.cjs');
assert.deepEqual(strings('const char* url="https://example.com"; // "ignore"\nconst char* s="Texte\\n\\\"oui\\\""; /* "ignored" */'),['https://example.com','Texte\n"oui"']);
assert.deepEqual(strings(`char c='"';char slash='\\\\'; char apostrophe='\\\''; text("Bonjour");`),['Bonjour']);
assert.deepEqual(strings('// "unterminated'),[]);assert.deepEqual(strings('/* "unterminated'),[]);
