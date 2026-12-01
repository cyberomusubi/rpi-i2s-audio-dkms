// SPDX-License-Identifier: GPL-2.0
/*
 * my_loader - register an ASoC simple-card for the Raspberry Pi I2S block
 *
 * Based on https://github.com/PaulCreaser/rpi-i2s-audio (originally written
 * for Linux 4.1.5, inspired by https://github.com/msperl/spi-config).
 *
 * DKMS-ready version:
 *   - builds on old and new kernels (simple-card API renamed in 6.7,
 *     SND_SOC_DAIFMT_CBM_CFM gone by 6.15)
 *   - platform device is allocated with platform_device_register_data()
 *     instead of a static struct (safe rmmod/insmod cycles)
 *   - I2S controller / codec names are module parameters
 *   - defaults: Pi Zero 2 W (3f203000.i2s), codec is bit/frame clock provider
 *
 * N.B. playback vs capture is determined by the codec choice.
 */
#include <linux/module.h>
#include <linux/kernel.h>
#include <linux/kmod.h>
#include <linux/err.h>
#include <linux/platform_device.h>
#include <linux/version.h>
#include <sound/soc.h>
#include <sound/simple_card.h>

#if LINUX_VERSION_CODE >= KERNEL_VERSION(6, 7, 0)
typedef struct simple_util_info i2s_card_info_t;      /* 6.7+ */
#else
typedef struct asoc_simple_card_info i2s_card_info_t; /* <= 6.6 */
#endif

/* Codec drives BCLK/LRCLK (= old CBM_CFM). New name exists since 5.15. */
#ifndef SND_SOC_DAIFMT_CBP_CFP
#define SND_SOC_DAIFMT_CBP_CFP SND_SOC_DAIFMT_CBM_CFM   /* older kernels */
#endif

/* Pi 1/Zero W: 20203000.i2s, Pi 2/3/Zero 2 W: 3f203000.i2s, Pi 4: fe203000.i2s */
static char *i2s_dev = "3f203000.i2s";
module_param(i2s_dev, charp, 0444);
MODULE_PARM_DESC(i2s_dev, "I2S controller device name (default 3f203000.i2s)");

static char *codec = "snd-soc-dummy";
module_param(codec, charp, 0444);
MODULE_PARM_DESC(codec, "Codec device name (default snd-soc-dummy)");

static char *codec_dai = "snd-soc-dummy-dai";
module_param(codec_dai, charp, 0444);
MODULE_PARM_DESC(codec_dai, "Codec DAI name (default snd-soc-dummy-dai)");

static struct platform_device *card_pdev;

static int __init my_loader_init(void)
{
	const char *dmaengine = "bcm2708-dmaengine"; /* legacy kernels only */
	i2s_card_info_t info = {
		.card      = "snd_rpi_simple_card",    /* snd_soc_card.name */
		.name      = "simple-card_codec_link", /* snd_soc_dai_link.name */
		.codec     = codec,
		.platform  = i2s_dev,
		.daifmt    = SND_SOC_DAIFMT_I2S | SND_SOC_DAIFMT_NB_NF |
			     SND_SOC_DAIFMT_CBP_CFP,
		.cpu_dai   = { .name = i2s_dev,   .sysclk = 0 },
		.codec_dai = { .name = codec_dai, .sysclk = 0 },
	};
	int ret;

	/* Not present on modern kernels (DMA is built in); failure is harmless. */
	ret = request_module(dmaengine);
	pr_debug("my_loader: request_module('%s'): %d\n", dmaengine, ret);

	/* simple-card copies what it needs from platform_data at probe time. */
	card_pdev = platform_device_register_data(NULL, "asoc-simple-card", 0,
						  &info, sizeof(info));
	if (IS_ERR(card_pdev)) {
		ret = PTR_ERR(card_pdev);
		pr_err("my_loader: failed to register asoc-simple-card: %d\n", ret);
		return ret;
	}

	pr_info("my_loader: registered asoc-simple-card (i2s=%s codec=%s dai=%s)\n",
		i2s_dev, codec, codec_dai);
	return 0;
}

static void __exit my_loader_exit(void)
{
	/* Unload snd-soc-simple-card / codec drivers manually if needed. */
	platform_device_unregister(card_pdev);
	pr_info("my_loader: unregistered asoc-simple-card\n");
}

module_init(my_loader_init);
module_exit(my_loader_exit);

MODULE_DESCRIPTION("ASoC simple-card I2S setup for Raspberry Pi");
MODULE_AUTHOR("Plugh Plover");
MODULE_LICENSE("GPL v2");
MODULE_VERSION("1.0");
