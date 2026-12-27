// SPDX-License-Identifier: GPL-2.0-only
#define pr_fmt(fmt) KBUILD_MODNAME ": " fmt

#include <linux/acpi.h>
#include <linux/dmi.h>
#include <linux/input.h>
#include <linux/module.h>
#include <linux/suspend.h>
#include <linux/workqueue.h>

static acpi_handle valz;
static struct input_dev *tablet;

static int read_panel(void)
{
	struct acpi_buffer buf = { ACPI_ALLOCATE_BUFFER, NULL };
	union acpi_object *obj;
	acpi_status status;
	int state = -EINVAL;

	status = acpi_evaluate_object(valz, "PLST", NULL, &buf);
	if (ACPI_FAILURE(status))
		return -EIO;

	obj = buf.pointer;
	if (obj && obj->type == ACPI_TYPE_BUFFER && obj->buffer.length == 1 &&
	    obj->buffer.pointer[0] <= 4)
		state = obj->buffer.pointer[0];
	ACPI_FREE(obj);
	return state;
}

static void report_panel(int state)
{
	/* PLST bit 0: reversed panel, bit 1: lid open; 4: undocked. */
	bool mode = state == 4 || (state & BIT(0));

	pr_info("PLST=%#x tablet=%d\n", state, mode);
	input_report_switch(tablet, SW_TABLET_MODE, mode);
	input_sync(tablet);
}

static void refresh_panel(struct work_struct *work)
{
	int state = read_panel();

	if (state < 0) {
		pr_warn_ratelimited("PLST unavailable, releasing tablet mode\n");
		input_report_switch(tablet, SW_TABLET_MODE, 0);
		input_sync(tablet);
		return;
	}
	report_panel(state);
}

static DECLARE_DELAYED_WORK(panel_work, refresh_panel);

static void panel_notify(acpi_handle handle, u32 event, void *data)
{
	/* Let the dock ID settle after a pair of dock/panel notifications. */
	if (event == 0x86 || event == 0x94)
		mod_delayed_work(system_dfl_wq, &panel_work, msecs_to_jiffies(300));
}

static int panel_pm(struct notifier_block *nb, unsigned long action, void *data)
{
	if (action == PM_POST_SUSPEND || action == PM_POST_HIBERNATION ||
	    action == PM_POST_RESTORE)
		mod_delayed_work(system_dfl_wq, &panel_work, msecs_to_jiffies(300));
	return NOTIFY_OK;
}

static struct notifier_block panel_notifier = { .notifier_call = panel_pm };

static int __init z20t_init(void)
{
	acpi_status status;
	int state, ret;

	if (!dmi_match(DMI_SYS_VENDOR, "TOSHIBA") ||
	    !dmi_match(DMI_PRODUCT_NAME, "PORTEGE Z20T-B"))
		return -ENODEV;
	status = acpi_get_handle(NULL, "\\_SB.VALZ", &valz);
	if (ACPI_FAILURE(status))
		return -ENODEV;
	state = read_panel();
	if (state < 0)
		return state;

	tablet = input_allocate_device();
	if (!tablet)
		return -ENOMEM;
	tablet->name = "Toshiba Z20T Tablet Mode Switch";
	tablet->phys = "toshiba-z20t/input0";
	tablet->id.bustype = BUS_HOST;
	input_set_capability(tablet, EV_SW, SW_TABLET_MODE);
	report_panel(state);
	ret = input_register_device(tablet);
	if (ret) {
		input_free_device(tablet);
		return ret;
	}
	ret = register_pm_notifier(&panel_notifier);
	if (ret)
		goto unregister;
	status = acpi_install_notify_handler(valz, ACPI_DEVICE_NOTIFY,
					     panel_notify, NULL);
	if (ACPI_FAILURE(status)) {
		ret = -EIO;
		unregister_pm_notifier(&panel_notifier);
		cancel_delayed_work_sync(&panel_work);
		goto unregister;
	}
	mod_delayed_work(system_dfl_wq, &panel_work, msecs_to_jiffies(300));
	return 0;

unregister:
	input_unregister_device(tablet);
	return ret;
}
module_init(z20t_init);

static void __exit z20t_exit(void)
{
	acpi_remove_notify_handler(valz, ACPI_DEVICE_NOTIFY, panel_notify);
	unregister_pm_notifier(&panel_notifier);
	cancel_delayed_work_sync(&panel_work);
	input_report_switch(tablet, SW_TABLET_MODE, 0);
	input_sync(tablet);
	input_unregister_device(tablet);
}
module_exit(z20t_exit);

MODULE_DESCRIPTION("Toshiba Portege Z20T-B reversible dock switch");
MODULE_VERSION("1.0");
MODULE_LICENSE("GPL");
