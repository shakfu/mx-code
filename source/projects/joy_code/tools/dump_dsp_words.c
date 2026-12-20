/* dump_dsp_words.c -- writes vocab/dsp_words.inc. Link against joy-max's libdsp:
 *   cc dump_dsp_words.c <joy-max>/build/source/projects/libdsp/libdsp.a -lm && ./a.out > ../vocab/dsp_words.inc */
#include <stdio.h>
const char *dsp_builtin_name(int i, int *n_inputs);
int main(void) {
	int n = 0;
	printf("/* libdsp vocabulary: dsp_builtin_name() rows {name, inputs}, -1 = unknown. */\n");
	for (int i = 0;; ++i) {
		const char *s = dsp_builtin_name(i, &n);
		if (!s) break;
		printf("{\"%s\", %d},\n", s, n);
	}
	return 0;
}
