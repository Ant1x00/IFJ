/**
 * IFJ 2026/27
 *
 * Unit tests for the symbol table (vv-BVS).
 * Generated with AI assistance (Claude), prompt: "napis mi test pre symtable:
 * vkladanie, duplicita, vyhladanie, uvolnenie, kontrola BVS a AVL vyvazenia".
 *
 * Build:  gcc -Wall -Wextra -std=c11 -g symtable_test.c symtable.c -o symtable_test
 * Run:    valgrind --leak-check=full ./symtable_test
 */
#include "error.h"
#include "symtable.h"
#include <stdio.h>
#include <string.h>

static int passed = 0;
static int failed = 0;

#define CHECK(cond, msg)                                                       \
  do {                                                                         \
    if (cond) {                                                                \
      passed++;                                                                \
    } else {                                                                   \
      failed++;                                                                \
      printf("FAIL: %s (line %d)\n", msg, __LINE__);                           \
    }                                                                          \
  } while (0)

/* ---------- helpers that only read the tree (no tree logic) ---------- */


// Real height of a subtree, computed from the structure
static int realHeight(symNodeS *n) {
  if (n == NULL)
    return 0;
  int l = realHeight(n->left);
  int r = realHeight(n->right);
  return 1 + (l > r ? l : r);
}

// Checks BVS ordering: every key is between min and max (NULL = no limit)
static int isBst(symNodeS *n, const char *min, const char *max) {
  if (n == NULL)
    return 1;
  if (min != NULL && strcmp(n->name, min) <= 0)
    return 0;
  if (max != NULL && strcmp(n->name, max) >= 0)
    return 0;
  return isBst(n->left, min, n->name) && isBst(n->right, n->name, max);
}

// Checks that the stored height matches the real height in every node
static int heightsOk(symNodeS *n) {
  if (n == NULL)
    return 1;
  if (n->height != realHeight(n))
    return 0;
  return heightsOk(n->left) && heightsOk(n->right);
}

// Checks AVL property: |height(left) - height(right)| <= 1 in every node
static int isBalanced(symNodeS *n) {
  if (n == NULL)
    return 1;
  int diff = realHeight(n->left) - realHeight(n->right);
  if (diff < -1 || diff > 1)
    return 0;
  return isBalanced(n->left) && isBalanced(n->right);
}

// Number of nodes in the tree
static int countNodes(symNodeS *n) {
  if (n == NULL)
    return 0;
  return 1 + countNodes(n->left) + countNodes(n->right);
}

/* ------------------------------- tests ------------------------------- */

static void testEmpty(void) {
  symTableS t;
  symTableInit(&t);
  CHECK(t.root == NULL, "empty table has NULL root");
  CHECK(symTableLookUp(&t, "x") == NULL, "lookup in empty table returns NULL");
  symTableFree(&t);
  CHECK(t.root == NULL, "root is NULL after free of empty table");
}

static void testInsertAndLookup(void) {
  symTableS t;
  symTableInit(&t);

  CHECK(symTableInsert(&t, "b", SYM_VAL, TYPE_INT) == 0, "insert b");
  CHECK(symTableInsert(&t, "a", SYM_VAR, TYPE_STRING) == 0, "insert a");
  CHECK(symTableInsert(&t, "c", SYM_PARAM, TYPE_DOUBLE) == 0, "insert c");

  symNodeS *n = symTableLookUp(&t, "a");
  CHECK(n != NULL, "lookup a found");
  if (n != NULL) {
    CHECK(strcmp(n->name, "a") == 0, "a has correct name");
    CHECK(n->kind == SYM_VAR, "a has kind VAR");
    CHECK(n->type == TYPE_STRING, "a has type STRING");
  }

  n = symTableLookUp(&t, "c");
  CHECK(n != NULL && n->kind == SYM_PARAM && n->type == TYPE_DOUBLE,
        "c has kind PARAM and type DOUBLE");

  CHECK(symTableLookUp(&t, "d") == NULL, "lookup of missing name returns NULL");
  CHECK(symTableLookUp(&t, "") == NULL, "lookup of empty name returns NULL");
  CHECK(countNodes(t.root) == 3, "tree has 3 nodes");
  CHECK(isBst(t.root, NULL, NULL), "tree keeps BVS order");

  symTableFree(&t);
  CHECK(t.root == NULL, "root is NULL after free");
}

static void testDuplicate(void) {
  symTableS t;
  symTableInit(&t);

  CHECK(symTableInsert(&t, "x", SYM_VAL, TYPE_INT) == 0, "insert x");
  CHECK(symTableInsert(&t, "x", SYM_VAR, TYPE_STRING) == ERR_SEM_REDEF,
        "second insert of x returns ERR_SEM_REDEF");

  symNodeS *n = symTableLookUp(&t, "x");
  CHECK(n != NULL && n->kind == SYM_VAL && n->type == TYPE_INT,
        "duplicate insert does not overwrite original");
  CHECK(countNodes(t.root) == 1, "duplicate insert does not add a node");

  symTableFree(&t);
}

static void testNameIsCopied(void) {
  symTableS t;
  symTableInit(&t);

  char buf[16];
  strcpy(buf, "temp");
  CHECK(symTableInsert(&t, buf, SYM_VAR, TYPE_INT) == 0, "insert from buffer");
  strcpy(buf, "XXXX"); // caller changes its buffer

  CHECK(symTableLookUp(&t, "temp") != NULL,
        "name is copied (not affected by caller's buffer)");

  symTableFree(&t);
}

static void testSimilarNames(void) {
  symTableS t;
  symTableInit(&t);
  const char *names[] = {"a", "A", "_a", "a_", "ab", "aB", "a1", "abc", "Ab"};
  int count = sizeof(names) / sizeof(names[0]);

  for (int i = 0; i < count; i++)
    CHECK(symTableInsert(&t, names[i], SYM_VAR, TYPE_INT) == 0,
          "insert similar name");
  for (int i = 0; i < count; i++)
    CHECK(symTableLookUp(&t, names[i]) != NULL, "lookup similar name");

  CHECK(countNodes(t.root) == count, "all similar names stored");
  CHECK(isBst(t.root, NULL, NULL), "similar names keep BVS order");
  symTableFree(&t);
}

// Inserts n generated names in the given order (0 = ascending,
// 1 = descending, 2 = zig-zag) and checks the tree
static void testMany(int order, const char *label) {
  symTableS t;
  symTableInit(&t);
  const int n = 1000;
  char name[16];
  int ok = 1;

  for (int i = 0; i < n; i++) {
    int k = i;
    if (order == 1)
      k = n - 1 - i;
    else if (order == 2)
      k = (i % 2 == 0) ? i / 2 : n - 1 - i / 2;
    sprintf(name, "v%04d", k);
    if (symTableInsert(&t, name, SYM_VAR, TYPE_INT) != 0)
      ok = 0;
  }
  printf("  %-12s height = %d (AVL expects about 10-14, plain BVS up to %d)\n",
         label, realHeight(t.root), n);

  CHECK(ok, "all 1000 inserts succeeded");
  CHECK(countNodes(t.root) == n, "tree has 1000 nodes");
  CHECK(isBst(t.root, NULL, NULL), "1000 nodes keep BVS order");

  for (int i = 0; i < n; i++) {
    sprintf(name, "v%04d", i);
    if (symTableLookUp(&t, name) == NULL)
      ok = 0;
  }
  CHECK(ok, "all 1000 names found");

  // These two pass only after AVL balancing is implemented
  CHECK(heightsOk(t.root), "[AVL] stored heights match real heights");
  CHECK(isBalanced(t.root), "[AVL] tree is balanced");

  symTableFree(&t);
}

// Small cases that trigger each rotation type once
static void testRotations(void) {
  const char *cases[4][3] = {
      {"c", "b", "a"}, // LL -> right rotation
      {"a", "b", "c"}, // RR -> left rotation
      {"c", "a", "b"}, // LR -> left-right rotation
      {"a", "c", "b"}, // RL -> right-left rotation
  };
  const char *labels[4] = {"[AVL] LL rotation", "[AVL] RR rotation",
                           "[AVL] LR rotation", "[AVL] RL rotation"};

  for (int i = 0; i < 4; i++) {
    symTableS t;
    symTableInit(&t);
    for (int j = 0; j < 3; j++)
      symTableInsert(&t, cases[i][j], SYM_VAR, TYPE_INT);
    // After balancing, "b" must be the root with "a" left and "c" right
    CHECK(t.root != NULL && strcmp(t.root->name, "b") == 0 &&
              t.root->left != NULL && strcmp(t.root->left->name, "a") == 0 &&
              t.root->right != NULL && strcmp(t.root->right->name, "c") == 0,
          labels[i]);
    CHECK(heightsOk(t.root), "[AVL] heights correct after rotation");
    symTableFree(&t);
  }
}

static void testFreeTwice(void) {
  symTableS t;
  symTableInit(&t);
  symTableInsert(&t, "x", SYM_VAR, TYPE_INT);
  symTableFree(&t);
  symTableFree(&t); // must not crash
  CHECK(t.root == NULL, "second free is safe");
}

int main(void) {
  printf("Basic tests\n");
  testEmpty();
  testInsertAndLookup();
  testDuplicate();
  testNameIsCopied();
  testSimilarNames();
  testFreeTwice();

  printf("Large tests\n");
  testMany(0, "ascending");
  testMany(1, "descending");
  testMany(2, "zig-zag");

  printf("Rotation tests\n");
  testRotations();

  printf("\npassed: %d, failed: %d\n", passed, failed);
  printf("([AVL] checks fail until balancing is implemented)\n");
  return failed == 0 ? 0 : 1;
}
