// SPDX-License-Identifier: GPL-2.0-only
/*
 * For tests in QEMU only (build/heat.sh), never on the disc: the sensors, the fans and the tables of an iMac G5, for its real fan control (windfarm_pm81).
 * The processor's heat follows its real load and speed, and goes away as fast as the fan turns. In /sys/module/fake_imac/parameters or on the kernel's
 * command line: air (percent that still gets through the vents), room (degrees), dead=1 (the sensor fails), missing=1 (at the start: no disk sensor, so
 * that the control loop never starts), heat (watts at full work).
 */
#include <linux/cpufreq.h>
#include <linux/init.h>
#include <linux/module.h>
#include <linux/of.h>
#include <linux/workqueue.h>
#include <asm/smu.h>
#include "windfarm.h"

static unsigned int air = 100, room = 25, dead, missing, heat = 60;
module_param(air, uint, 0644); module_param(room, uint, 0644); module_param(dead, uint, 0644); module_param(missing, uint, 0444); module_param(heat, uint, 0644);

static int temp = 45000, watts;				/* thousandths of a degree and of a watt */
static int fans[3] = { 1000, 1000, 1000 };
enum { MOST = 3800, LEAST = 800 };

/* what windfarm_pm81 asks the SMU for (it is compiled with fake_sdb in the place of smu_get_sdb_partition) */
const struct smu_sdbp_header *fake_sdb(int id, unsigned int *size);
const struct smu_sdbp_header *fake_sdb(int id, unsigned int *size)
{
	static struct { struct smu_sdbp_header h; struct smu_sdbp_fvt d; } fvt = { { SMU_SDB_FVT_ID }, { .maxtemp = 90 } };
	static struct { struct smu_sdbp_header h; struct smu_sdbp_cpupiddata d; } pid = { { SMU_SDB_CPUPIDDATA_ID }, { .target_temp_delta = 18, .history_len = 4, .power_adj = 2, .max_power = 62, .gp = 15 << 20, .gr = 0, .gd = 48 << 20 } };
	static struct { struct smu_sdbp_header h; struct smu_sdbp_sensortree d; } tree = { { SMU_SDB_SENSORTREE_ID }, { .model_id = 2 } };

	if (size)
		*size = 0;
	return id == SMU_SDB_FVT_ID ? &fvt.h : id == SMU_SDB_CPUPIDDATA_ID ? &pid.h : id == SMU_SDB_SENSORTREE_ID ? &tree.h : NULL;
}

static void live(struct work_struct *w);
static DECLARE_DELAYED_WORK(life, live);
static void live(struct work_struct *w)		/* a quarter of a second */
{
	static u64 idle0, wall0;
	u64 wall, idle = get_cpu_idle_time(0, &wall, 1);
	int d = max(1, (int)(wall - wall0)), busy = clamp(1000 - (int)div_u64((idle - idle0) * 1000, d), 0, 1000), carry;

	idle0 = idle;
	wall0 = wall;
	watts = heat * (250 + busy * 3 / 4);
	if (cpufreq_quick_get(0) && cpufreq_quick_get(0) < 2000000)
		watts = watts * 35 / 100;
	carry = 350 + 1300 * fans[0] / MOST * (int)air / 100;	/* thousandths of a watt for each degree */
	temp += (watts - (temp - (int)room * 1000) / 100 * carry / 10) / 4 / 40;
	schedule_delayed_work(&life, HZ / 4);
}

static int fan_set(struct wf_control *c, s32 v) { fans[(long)c->priv] = clamp(v, LEAST, MOST); return 0; }
static int fan_get(struct wf_control *c, s32 *v) { *v = fans[(long)c->priv]; return 0; }
static s32 fan_min(struct wf_control *c) { return LEAST; }
static s32 fan_max(struct wf_control *c) { return MOST; }
static const struct wf_control_ops fan_ops = { .set_value = fan_set, .get_value = fan_get, .get_min = fan_min, .get_max = fan_max, .owner = THIS_MODULE };
static struct wf_control c[3] = { { .name = "cpu-fan", .priv = (void *)0 }, { .name = "system-fan", .priv = (void *)1 }, { .name = "drive-bay-fan", .priv = (void *)2 } };

static int feel(struct wf_sensor *s, s32 *v)
{
	if (dead)
		return -EIO;
	*v = s->priv ? ((long)s->priv == 1 ? watts : 44000) / 1000 << 16 : (temp / 1000 << 16) + (temp % 1000 << 16) / 1000;
	return 0;
}
static const struct wf_sensor_ops feel_ops = { .get_value = feel, .owner = THIS_MODULE };
static struct wf_sensor s[3] = { { .name = "cpu-temp", .priv = (void *)0 }, { .name = "cpu-power", .priv = (void *)1 }, { .name = "hd-temp", .priv = (void *)2 } };

static int __init fake_start(void)
{
	int i;

	if (!of_machine_is_compatible("PowerMac8,2"))
		return 0;
	pr_info("fake-imac: an iMac G5's sensors and fans, simulated, for tests\n");
	for (i = 0; i < 3; i++) {
		c[i].ops = &fan_ops;
		c[i].type = WF_CONTROL_RPM_FAN;
		wf_register_control(&c[i]);
	}
	for (i = 0; i < 3 - !!missing; i++) {
		s[i].ops = &feel_ops;
		wf_register_sensor(&s[i]);
	}
	schedule_delayed_work(&life, HZ);
	return 0;
}
late_initcall(fake_start);
