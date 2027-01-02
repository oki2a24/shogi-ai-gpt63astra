.PHONY: all test
all:
	$(MAKE) -C kohaku
	$(MAKE) -C minamo
	$(MAKE) -C hayate
	$(MAKE) -C akatsuki
	$(MAKE) -C ibuki
	$(MAKE) -C nagi
	$(MAKE) -C mio
	$(MAKE) -C hibiki
	$(MAKE) -C saku
	$(MAKE) -C saku-1.1
	$(MAKE) -C toki
	$(MAKE) -C kasumi

test:
	$(MAKE) -C kohaku test
	$(MAKE) -C minamo test
	$(MAKE) -C hayate test
	$(MAKE) -C akatsuki test
	$(MAKE) -C ibuki test
	$(MAKE) -C nagi test
	$(MAKE) -C mio test
	$(MAKE) -C hibiki test
	$(MAKE) -C saku test
	$(MAKE) -C saku-1.1 test
	$(MAKE) -C toki test
	$(MAKE) -C kasumi test
