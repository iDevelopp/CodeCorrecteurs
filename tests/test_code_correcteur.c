/* Unit and exhaustive tests for the Hamming (7,4) implementation. */
#include "../code_correcteur.h"

#include <string.h>

#define K 4U
#define N 7U
#define NB_MESSAGES 16U

static int nb_checks = 0;
static int nb_failures = 0;

#define CHECK_EQ(actual, expected)                                             \
	do {                                                                       \
		long a_ = (long)(actual), e_ = (long)(expected);                       \
		nb_checks++;                                                           \
		if (a_ != e_) {                                                        \
			nb_failures++;                                                     \
			fprintf(stderr, "%s:%d: %s = %ld, expected %ld\n", __FILE__,       \
			        __LINE__, #actual, a_, e_);                                \
		}                                                                      \
	} while (0)

static VECTEUR G[K] = {0x51, 0x72, 0x34, 0x68};
static VECTEUR H[N - K] = {0x17, 0x2E, 0x4B};

/* Runs `call` with stdout redirected to a file, then loads it in `buffer`. */
#define CAPTURE(buffer, call)                                                  \
	do {                                                                       \
		FILE *f_;                                                              \
		size_t len_;                                                           \
		fflush(stdout);                                                        \
		f_ = freopen("build/stdout.txt", "w+", stdout);                        \
		if (f_ == NULL) exit(2);                                               \
		call;                                                                  \
		fflush(stdout);                                                        \
		rewind(stdout);                                                        \
		len_ = fread(buffer, 1, sizeof(buffer) - 1, stdout);                   \
		buffer[len_] = '\0';                                                   \
	} while (0)

static void test_vecteurs(void) {
	CHECK_EQ(pow2(0), 1);
	CHECK_EQ(pow2(7), 128);
	CHECK_EQ(vecteur_vide(N), 0);
	CHECK_EQ(vecteur(4, 5), 5);
	CHECK_EQ(vecteur(4, 0x15), 5); /* truncated to 4 bits */
	CHECK_EQ(vecteur(8, 255), 255);
	CHECK_EQ(valeur(0x51, N), 0x51);
	CHECK_EQ(valeur(0x51, 4), 1);
}

static void test_poids_et_distance(void) {
	CHECK_EQ(poids(0, N), 0);
	CHECK_EQ(poids(0x7F, N), 7);
	CHECK_EQ(poids(0x7F, 3), 3);
	CHECK_EQ(diff(0x51, 0x72, N), 0x23);
	CHECK_EQ(hamming(0x51, 0x51, N), 0);
	CHECK_EQ(hamming(0x51, 0x72, N), 3);
	CHECK_EQ(hamming(0x51, 0x72, 0), 0);
}

static void test_mots(void) {
	VECTEUR *m = mots(K);
	CHECK_EQ(mots(0) == NULL, 1);
	CHECK_EQ(m != NULL, 1);
	for (uint i = 0; m != NULL && i < NB_MESSAGES; i++) CHECK_EQ(m[i], i);
	free(m);
}

static void test_code_lineaire(void) {
	VECTEUR code[NB_MESSAGES];

	for (uint m = 0; m < NB_MESSAGES; m++) {
		code[m] = encode(G, (VECTEUR)m, K, N);
		CHECK_EQ(syndrome(H, code[m], K, N), 0); /* G and H are consistent */
		CHECK_EQ(code[m] & 0x0F, m);             /* the code is systematic */
	}
	/* Linearity: the sum of two codewords encodes the sum of the messages. */
	for (uint a = 0; a < NB_MESSAGES; a++)
		for (uint b = 0; b < NB_MESSAGES; b++)
			CHECK_EQ(code[a] ^ code[b], code[a ^ b]);

	CHECK_EQ(dist_min(code, N, NB_MESSAGES), 3);
	CHECK_EQ(dist_min(code, N, 1), 0);
	CHECK_EQ(capacite_decodage(3), 1);
	CHECK_EQ(capacite_decodage(4), 1);
	CHECK_EQ(capacite_decodage(5), 2);
	CHECK_EQ(capacite_decodage(0), 0);
	CHECK_EQ(encode(G, 5, 0, N), 0);
	CHECK_EQ(encode(G, 5, K, 0), 0);
}

static void test_bruite(void) {
	VECTEUR v = 0;
	CHECK_EQ(bruite(&v, N, 3), 8);
	CHECK_EQ(v, 8); /* modified in place */
	CHECK_EQ(bruite(&v, N, 3), 0);
	CHECK_EQ(bruite(&v, N, N), 0); /* out of range: unchanged */
}

static void test_correction(void) {
	VECTEUR h_incomplete[N - K] = {0x01, 0x00, 0x00};

	CHECK_EQ(indice_colonne(0, H, K, N), -1);
	CHECK_EQ(indice_colonne(1, NULL, K, N), -1);
	CHECK_EQ(indice_colonne(7, h_incomplete, K, N), -1); /* no such column */
	CHECK_EQ(corrige(0x02, H, K, N), 0x00);

	/* Exhaustive round trip: every message, without and with each error. */
	for (uint m = 0; m < NB_MESSAGES; m++) {
		VECTEUR sent = encode(G, (VECTEUR)m, K, N);
		CHECK_EQ(corrige(sent, H, K, N), sent);
		CHECK_EQ(decode(sent, K, N), m);
		for (uint bit = 0; bit < N; bit++) {
			VECTEUR received = sent;
			bruite(&received, N, bit);
			CHECK_EQ(syndrome(H, received, K, N) != 0, 1);
			CHECK_EQ(corrige(received, H, K, N), sent);
			CHECK_EQ(decode(corrige(received, H, K, N), K, N), m);
		}
	}
}

/* Documents the theoretical limit: d = 3, so two errors are miscorrected. */
static void test_deux_erreurs_non_corrigees(void) {
	for (uint a = 0; a < N; a++)
		for (uint b = a + 1; b < N; b++) {
			VECTEUR v = encode(G, 5, K, N);
			VECTEUR sent = v;
			bruite(&v, N, a);
			bruite(&v, N, b);
			CHECK_EQ(corrige(v, H, K, N) != sent, 1);
		}
}

static void test_affichage(void) {
	char out[256];
	VECTEUR id[2] = {0x01, 0x02};
	VECTEUR lignes[2] = {0x03, 0x00};

	CAPTURE(out, affiche_vecteur(0x05, 4)); /* least significant bit first */
	CHECK_EQ(strcmp(out, "(1, 0, 1, 0)"), 0);
	CAPTURE(out, affiche_matrice(id, 2, 2, 0));
	CHECK_EQ(strcmp(out, "[10]\n[01]\n"), 0);
	CAPTURE(out, affiche_matrice(lignes, 2, 2, 0));
	CHECK_EQ(strcmp(out, "[11]\n[00]\n"), 0);
	CAPTURE(out, affiche_matrice(lignes, 2, 2, 1)); /* transposed */
	CHECK_EQ(strcmp(out, "[10]\n[10]\n"), 0);
	CAPTURE(out, vecteur(4, 300));
	CHECK_EQ(strstr(out, "Warning") != NULL, 1);
}

int main(void) {
	test_vecteurs();
	test_poids_et_distance();
	test_mots();
	test_code_lineaire();
	test_bruite();
	test_correction();
	test_deux_erreurs_non_corrigees();
	test_affichage();
	fprintf(stderr, "%d checks, %d failure(s)\n", nb_checks, nb_failures);
	return nb_failures == 0 ? EXIT_SUCCESS : EXIT_FAILURE;
}
