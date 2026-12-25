#include "test.h"

static int chosen(Json *j, unsigned attempts) {
  return mcp_string(mcp_field(j, "schema"), "repair-proposal-v1") &&
         mcp_string(mcp_field(j, "status"), "unique") && count(j, "attempted", attempts) &&
         count(j, "passing", 1) && count(j, "unresolved", 0);
}

static int explicit_choice(const char *suggest, const char *errand, const char *output) {
  char offset[24];
  const char *args[] = {suggest, "--errand", errand, "--file", "test/workflows/errand/commit.lang",
    "--def", "canCommit", "--law", "commitLaw", "--at", offset, "--output", output,
    "--with", "boolAnd", "--with", "unknownFunction", NULL};
  const char *site;
  Buffer src = {0};
  Json *j;
  if (!read_input(args[4], SOURCE_CAP, &src) || !(site = strstr(src.data, "boolOr"))) return 0;
  snprintf(offset, sizeof offset, "%u", (unsigned)(site - src.data));
  release(&src);
  j = call(args, 2);
  if (!count(j, "passing", 1) || !count(j, "unresolved", 1) ||
      !literal(mcp_field(j, "selected"), "null") || !access(output, F_OK)) return 0;
  args[15] = NULL;
  return chosen(call(args, 0), 1) && !unlink(output);
}

static int staged_dependency(const char *suggest, const char *errand, const char *output) {
  char dir[] = "build/wf-imports-XXXXXXXX", path[256];
  const char *init[] = {"/usr/bin/git", "init", "-q", "--template=", dir, NULL};
  const char *add[] = {"/usr/bin/git", "-c", "core.hooksPath=/dev/null", "-C", dir, "add",
                       "--", "client/request.lang", "rules/limits.lang", NULL};
  const char *run[] = {suggest, "--errand", errand, "--staged", dir, "--entry",
    "client/request.lang", "--file", "rules/limits.lang", "--def", "fitsCapacity",
    "--law", "requiredCapacity", "--output", output, NULL};
  const char *folders[] = {"client", "rules"};
  Buffer source = {0}, invalid = {"invalid\n", 8};
  unsigned i;
  Json *j;
  if (!mkdtemp(dir) || !fixture_command(init)) return 0;
  for (i = 0; i < 2; ++i) {
    snprintf(path, sizeof path, "test/workflows/errand/project/%s", add[7 + i]);
    if (!read_input(path, SOURCE_CAP, &source)) return 0;
    snprintf(path, sizeof path, "%s/%s", dir, folders[i]);
    if (mkdir(path, 0700)) return 0;
    snprintf(path, sizeof path, "%s/%s", dir, add[7 + i]);
    if (!write_input(path, source)) return 0;
    release(&source);
  }
  if (!fixture_command(add)) return 0;
  for (i = 0; i < 2; ++i) {
    snprintf(path, sizeof path, "%s/%s", dir, add[7 + i]);
    if (unlink(path) || !write_input(path, invalid)) return 0;
  }
  j = call(run, 0);
  return chosen(j, 2) && mcp_field(j, "index") && mcp_field(j, "index")->kind == JSON_STRING
    && !unlink(output);
}

static int diagnostic_cases(const char *compiler, int payoff, const char *out) {
  char report[PATH_CAP + 32];
  const char *check[] = {compiler, "check", "--json",
    payoff ? "test/workflows/payoff/window.lang" : "test/workflows/errand/commit.lang", NULL};
  const char *args[] = {bin, "--from-check", report, payoff ? "--payoff" : "--errand",
    compiler, "--file", check[3], "--def", payoff ? "clipWindow" : "canCommit",
    "--output", out, payoff ? "--pair" : NULL, NULL};
  const char *conflict[] = {bin, "--from-check", report, args[3], compiler, "--file", check[3],
    "--def", args[8], "--law", payoff ? "requestedWindow" : "commitLaw", NULL};
  Buffer captured = {0};
  char *line;
  int ok;
  snprintf(report, sizeof report, "%s/red.json", host.scratch);
  if (command(&host, check, &captured) != 1 || !write_input(report, captured)) return 0;
  ok = chosen(call(args, 0), payoff ? 8 : 1) && !unlink(out) &&
       !call(conflict, 2) && !unlink(report);
  line = strstr(captured.data, payoff ? "\"line\":4" : "\"line\":5");
  if (!line) return 0;
  line[7] = '6';
  if (!write_input(report, captured)) return 0;
  release(&captured);
  ok = ok && !call(args, 2) && access(out, F_OK) && !unlink(report);
  return ok;
}

static int adapters(const char *errand, const char *payoff) {
  char suggest[PATH_CAP + 32], output[PATH_CAP + 64];
  char project[PATH_CAP + 32], request[PATH_CAP + 64], rules[PATH_CAP + 64];
  const char *one[] = {suggest, "--errand", errand, "--file", "test/workflows/errand/commit.lang",
    "--def", "canCommit", "--law", "commitLaw", "--output", output, NULL};
  const char *two[] = {suggest, "--payoff", payoff, "--file", "test/workflows/payoff/window.lang",
    "--def", "clipWindow", "--law", "requestedWindow", "--pair", "--output", output, NULL};
  const char *many[] = {suggest, "--errand", errand, "--project", "test/workflows/errand/project",
    "--entry", "client/request.lang", "--file", "rules/limits.lang", "--def", "fitsCapacity",
    "--law", "requiredCapacity", "--output", output, NULL};
  const char *check[] = {errand, "check", "--json", output, NULL};
  const char *fmt[] = {errand, "fmt", "--check", output, NULL};
  Buffer caller = {0};
  Json *j;
  unsigned files;
  snprintf(suggest, sizeof suggest, "%s/repair-suggest", root);
  snprintf(output, sizeof output, "%s/green.lang", host.scratch);
  if (!chosen(call(one, 0), 1) || !literal(mcp_field(call(check, 0), "ok"), "true")
      || !fixture_command(fmt)) return 0;
  /* No overwrite and no accepting a response from the wrong language. */
  if (call(one, 2) || unlink(output) || !explicit_choice(suggest, errand, output)) return 0;
  if (!diagnostic_cases(errand, 0, output)) return 0;
  if (payoff) {
    if (!diagnostic_cases(payoff, 1, output)) return 0;
    one[2] = payoff;
    if (call(one, 2) || access(output, F_OK) == 0) return 0;
    check[0] = payoff;
    fmt[0] = payoff;
    if (!chosen(call(two, 0), 8) || !literal(mcp_field(call(check, 0), "ok"), "true")
        || !fixture_command(fmt) || unlink(output)) return 0;
  }
  snprintf(project, sizeof project, "%s/client", host.scratch);
  snprintf(rules, sizeof rules, "%s/rules", host.scratch);
  snprintf(request, sizeof request, "%s/request.lang", project);
  snprintf(output, sizeof output, "%s/rules/limits.lang", host.scratch);
  if (mkdir(project, 0700) || mkdir(rules, 0700) ||
      !read_input("test/workflows/errand/project/client/request.lang", SOURCE_CAP, &caller) ||
      !write_input(request, caller)) return 0;
  release(&caller);
  j = call(many, 0);
  if (!chosen(j, 2) || !unsigned_json(mcp_field(j, "files"), &files) || files != 2) return 0;
  check[0] = errand;
  check[3] = request;
  if (!literal(mcp_field(call(check, 0), "ok"), "true")) return 0;
  if (unlink(output) || !staged_dependency(suggest, errand, output) ||
      unlink(request) || rmdir(project) || rmdir(rules)) return 0;
  many[6] = "../client/request.lang";
  return !call(many, 2);
}

static int temporary_case(const char *errand) {
  const char *args[] = {bin, "--errand", errand, "--file", "test/workflows/errand/commit.lang",
    "--def", "canCommit", "--law", "commitLaw", NULL};
  return uses_tmpdir(args, 0);
}

int main(int argc, char **argv) {
  if ((argc != 2 && argc != 3) || !start(argv[0], "repair-suggest")) return 2;
  return finish(adapters(argv[1], argc == 3 ? argv[2] : NULL) && temporary_case(argv[1]),
                argc == 3 ? "Errand and Payoff" : "Errand");
}
