# ============================================================
# bsp-hello.mk — Buildroot 包配方（第 12 课示范）
# 讲解：Buildroot 包 = 一个目录 + 两个文件（Config.in + .mk）。
# .mk 定义"源码从哪来、怎么编、怎么装"。
# 使用方法：
#   cp -r package-bsp-hello/package/bsp-hello <buildroot>/package/
#   make menuconfig 里 Target packages 就会出现 "bsp-hello"
# ============================================================

# 版本与源码位置（本地目录型：教学最简）
BSP_HELLO_VERSION = 1.0
BSP_HELLO_SITE = $(BR2_ROOTFS_OVERLAY)/../bsp-hello-src
BSP_HELLO_SITE_METHOD = local

define BSP_HELLO_BUILD_CMDS
	$(TARGET_CC) $(TARGET_CFLAGS) -o $(@D)/bsp-hello $(BSP_HELLO_SITE)/main.c
endef

define BSP_HELLO_INSTALL_TARGET_CMDS
	$(INSTALL) -D -m 0755 $(@D)/bsp-hello $(TARGET_DIR)/usr/bin/bsp-hello
endef

$(eval $(generic-package))
