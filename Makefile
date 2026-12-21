TOOL = repair-suggest
PAYOFF ?= $(abspath ../payoff-lang/build/langc)
CHECK_ARGS = "$(abspath $(ERRAND))"
include core/tool.mk

.PHONY: check-payoff
check-payoff: all $(OUT)/check
	test -x "$(PAYOFF)"
	$(OUT)/check "$(abspath $(ERRAND))" "$(abspath $(PAYOFF))"
