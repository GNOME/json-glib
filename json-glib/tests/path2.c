// SPDX-FileCopyrightText: 2024 GNOME Foundation
//
// SPDX-License-Identifier: LGPL-2.1-or-later

#include <string.h>
#include <glib.h>
#include <json-glib/json-glib.h>

static const char *test_json = "[ 0, 1, 2, 3, 4, 5, 6 ]";

static const struct {
  const char *desc;
  const char *expr;
  const char *res;
} test_slices[] = {
  {
    "Forward slice",
    "$[:5:1]",
    "[0,1,2,3,4]",
  },
  {
    "Forward slice with end beyond array length",
    "$[:10:1]",
    "[0,1,2,3,4,5,6]",
  },
  {
    "Forward slice with negative start and implicit end",
    "$[-3::]",
    "[4,5,6]",
  },
  {
    "Negative step selects elements after end index",
    "$[:5:-1]",
    "[6]",
  },
  {
    "Reverse from beyond end to index 0 exclusive",
    "$[5:0:-1]",
    "[5,4,3,2,1]",
  },
  {
    "Forward step with inverted range yields empty",
    "$[5:0:1]",
    "[]",
  },
  {
    "Reverse entire array",
    "$[::-1]",
    "[6,5,4,3,2,1,0]",
  },
  {
    "Negative step with non-inverted range yields empty",
    "$[0:5:-2]",
    "[]",
  },
  {
    "Reverse with step -2 from beyond end",
    "$[5:0:-2]",
    "[5,3,1]",
  },
};

static void
test_slice_valid (gconstpointer data)
{
  const int index_ = GPOINTER_TO_INT (data);
  const char *expr = test_slices[index_].expr;
  const char *desc = test_slices[index_].desc;

  JsonPath *path = json_path_new ();
  GError *error = NULL;

  g_test_message ("* %s ('%s')", desc, expr);

  g_assert_true (json_path_compile (path, expr, &error));
  g_assert_no_error (error);

  g_object_unref (path);
}

static void
test_slice_match (gconstpointer data)
{
  const int index_ = GPOINTER_TO_INT (data);
  const char *desc = test_slices[index_].desc;
  const char *expr = test_slices[index_].expr;
  const char *res  = test_slices[index_].res;

  JsonParser *parser = json_parser_new ();
  JsonGenerator *gen = json_generator_new ();
  JsonPath *path = json_path_new ();
  JsonNode *root;
  JsonNode *matches;
  char *str;

  json_parser_load_from_data (parser, test_json, -1, NULL);
  root = json_parser_get_root (parser);

  g_assert_true (json_path_compile (path, expr, NULL));

  matches = json_path_match (path, root);
  g_assert_true (JSON_NODE_HOLDS_ARRAY (matches));

  json_generator_set_root (gen, matches);
  str = json_generator_to_data (gen, NULL);

  g_test_message ("* %s ('%s') =>\n"
                  "- result:   %s\n"
                  "- expected: %s",
                  desc, expr,
                  str,
                  res);

  g_assert_cmpstr (str, ==, res);

  g_free (str);
  json_node_free (matches);

  g_object_unref (parser);
  g_object_unref (path);
  g_object_unref (gen);
}

int
main (int   argc,
      char *argv[])
{
  guint i;

  g_test_init (&argc, &argv, NULL);

  for (i = 0; i < G_N_ELEMENTS (test_slices); i++)
    {
      char *path;

      path = g_strdup_printf ("/path/slice/valid/%d", i + 1);
      g_test_add_data_func (path, GINT_TO_POINTER (i), test_slice_valid);
      g_free (path);

      path = g_strdup_printf ("/path/slice/match/%d", i + 1);
      g_test_add_data_func (path, GINT_TO_POINTER (i), test_slice_match);
      g_free (path);
    }

  return g_test_run ();
}
