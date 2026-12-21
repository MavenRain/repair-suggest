#include "workflows/workflow.h"

static int usage(int code) {
  fputs("Usage: repair-suggest [--from-check REPORT] (--errand COMPILER | --payoff COMPILER)\n"
        "       --file FILE --def NAME ... [--law NAME ...] [--output NEW] [--evidence NEW]\n"
        "       [--at BYTE ...] [--with ATOM ...] [--pair] [--project DIR | --staged DIR] [--entry FILE]\n"
        "Choose --law or a saved diagnostic. Compiler paths must be absolute.\n"
        "Exit 0 for unique, 1 for ambiguous or absent, 2 for incomplete or invalid.\n",
        code ? stderr : stdout);
  return code;
}

/* Treat a saved native report only as a selector. The checker must still
   reproduce the named failure on the current input before trials start. */
static int select_law(const char *path, Language *lang, unsigned *line, char claim[101]) {
  JsonFrame frame;
  Buffer saved = {0};
  Json *report, *schema, *ds, *first, *name, *counts, *entries;
  unsigned parsed, typed, proofs;
  int ok = 0;
  if (!read_input(path, OUTPUT_CAP, &saved)) return 0;
  report = mcp_parse(&frame, saved.data, saved.len);
  schema = mcp_field(report, "schema");
  counts = mcp_field(report, "counts");
  entries = mcp_field(report, "entries");
  ds = mcp_field(report, "diagnostics");
  if (mcp_string(schema, "errand-check-v1") && entries && entries->kind == JSON_ARRAY)
    *lang = ERRAND_GUEST;
  else if (mcp_string(schema, "payoff-check-v1")) *lang = PAYOFF_GUEST;
  else goto done;
  if (!literal(mcp_field(report, "ok"), "false") ||
      !unsigned_json(mcp_field(counts, "parsed"), &parsed) ||
      !unsigned_json(mcp_field(counts, "typed"), &typed) || typed >= parsed ||
      !unsigned_json(mcp_field(counts, *lang == ERRAND_GUEST ? "laws" : "laws_discharged"),
                     &proofs) || proofs > typed || !ds || ds->kind != JSON_ARRAY) goto done;
  first = ds->first;
  name = mcp_field(first, "def");
  if (!first || first->next || !mcp_string(mcp_field(first, "code"), "PATH_END") ||
      !unsigned_json(mcp_field(first, "line"), line) || !*line ||
      !name || name->kind != JSON_STRING || name->value.size > 100 ||
      memchr(name->value.data, 0, name->value.size)) goto done;
  memcpy(claim, name->value.data, name->value.size);
  claim[name->value.size] = 0;
  ok = identifier(claim);
done:
  release(&saved);
  return ok;
}

int main(int argc, char **argv) {
  static Session session;
  Language diagnostic = REPAIR;
  char claim[101];
  if (argc == 2 && !strcmp(argv[1], "--help")) return usage(0);
  session.opts.mode = PROPOSE;
  if (argc >= 3 && !strcmp(argv[1], "--from-check")) {
    if (!select_law(argv[2], &diagnostic, &session.opts.diagnostic_line, claim)) {
      fputs("Expected a single native PATH_END diagnostic\n", stderr);
      return 2;
    }
    argv[1] = "--law";
    argv[2] = claim;
  }
  if (!parse_options(&session.opts, argc, argv) || !session.opts.compiler) return usage(2);
  if (diagnostic != REPAIR && (diagnostic != session.opts.lang || session.opts.checks != 1))
    return usage(2);
  return run_workflow(&session, argv[0], NULL);
}
