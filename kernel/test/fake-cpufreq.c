// SPDX-License-Identifier: GPL-2.0-only
/* For tests in QEMU only (build/faults.sh, build/heat.sh), never on the disc: a speed driver that starts where the G5's (pmac64-cpufreq) does. fake_cpufreq.off=1: none. */
#include <linux/cpufreq.h>
#include <linux/init.h>
#include <linux/module.h>
static bool off;
module_param(off, bool, 0444);
static struct cpufreq_frequency_table table[] = { { .frequency = 2500000 }, { .frequency = 1250000 }, { .frequency = CPUFREQ_TABLE_END } };
static unsigned int now = 2500000;
static int fake_target(struct cpufreq_policy *p, unsigned int i) { now = table[i].frequency; return 0; }
static unsigned int fake_get(unsigned int cpu) { return now; }
static int fake_init(struct cpufreq_policy *p) { cpufreq_generic_init(p, table, 12000); return 0; }
static struct cpufreq_driver fake = { .name = "fake-g5", .init = fake_init, .verify = cpufreq_generic_frequency_table_verify, .target_index = fake_target, .get = fake_get };
static int __init fake_start(void) { if (off) return 0; pr_info("fake-g5: a stand-in speed driver, for tests\n"); return cpufreq_register_driver(&fake); }
module_init(fake_start);
