.PHONY: all test
all:
	$(MAKE) -C kohaku
	$(MAKE) -C minamo
	$(MAKE) -C hayate

test:
	$(MAKE) -C kohaku test
	$(MAKE) -C minamo test
	$(MAKE) -C hayate test
