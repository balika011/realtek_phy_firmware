// SPDX-License-Identifier: GPL-2.0

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#if !defined(__has_include) || __has_include(<endian.h>)
#include <endian.h>
#elif __has_include(<sys/endian.h>)
#include <sys/endian.h>
#elif __has_include(<libkern/OSByteOrder.h>)
#include <libkern/OSByteOrder.h>
#define htole16(x) OSSwapHostToLittleInt16(x)
#elif defined(__LITTLE_ENDIAN__)
#define htole16(x) ((uint16_t)(x))
#elif defined(__BIG_ENDIAN__)
static uint16_t htole16(uint16_t x) { return x << 8 | x >> 8; }
#else
#include <endian.h>
#endif

#include "phy_patch.h"

int phy_patch_op(rt_phy_patch_db_t *pPhy_patchDb, struct phy_device *phydev, uint8_t patch_op, uint16_t portmask, uint16_t pagemmd, uint16_t addr, uint8_t msb, uint8_t lsb, uint16_t data)
{
    rtk_hwpatch_mainline_t op;

    op.patch_op = patch_op;
    op.portmask = portmask;
    op.pagemmd  = htole16(pagemmd);
    op.addr     = htole16(addr);
    op.msb      = msb;
    op.lsb      = lsb;
    op.data     = htole16(data);

    return pPhy_patchDb->fPatch_op(phydev, &op);
}

static int _phy_patch_process(struct phy_device *phydev, rtk_hwpatch_t *pPatch, int size)
{
	int i = 0;
	int ret = 0;
	int n;
	rtk_hwpatch_mainline_t patch;
	rt_phy_patch_db_t *pPatchDb = NULL;

	PHYPATCH_DB_GET(phydev, pPatchDb);

	if (size <= 0)
	{
		return 0;
	}
	n = size / sizeof(rtk_hwpatch_t);

	for (i = 0; i < n; i++)
	{
		patch.patch_op = pPatch[i].patch_op;
		patch.portmask = pPatch[i].portmask;
		patch.pagemmd = htole16(pPatch[i].pagemmd);
		patch.addr = htole16(pPatch[i].addr);
		patch.msb = pPatch[i].msb;
		patch.lsb = pPatch[i].lsb;
		patch.data = htole16(pPatch[i].data);

		ret = pPatchDb->fPatch_op(phydev, &patch);
		if (ret < 0)
		{
			printf("%s failed! %u[%u][0x%X][0x%X][0x%X] ret=0x%X\n", __FUNCTION__,
					   i + 1, patch.patch_op, patch.pagemmd, patch.addr, patch.data, ret);
			return ret;
		}
	}
	return 0;
}

static int phy_patch(struct phy_device *phydev)
{
	int ret = 0;
	uint32_t i = 0;
	uint8_t patch_type = 0;
	rt_phy_patch_db_t *pPatchDb = NULL;

	PHYPATCH_DB_GET(phydev, pPatchDb);

	if ((pPatchDb == NULL) || (pPatchDb->fPatch_op == NULL) || (pPatchDb->fPatch_flow == NULL))
	{
		return -EINVAL;
	}

	for (i = 0; i < RTK_PATCH_SEQ_MAX; i++)
	{
		patch_type = pPatchDb->table[i].patch_type;

		if (RTK_PATCH_TYPE_IS_DATA(patch_type))
		{
			ret = _phy_patch_process(phydev, pPatchDb->table[i].patch.data.conf, pPatchDb->table[i].patch.data.size);
			if (ret < 0)
			{
				printf("id:%u patch-%u failed. ret:0x%X\n", i, patch_type, ret);
				return ret;
			}
		}
		else if (RTK_PATCH_TYPE_IS_FLOW(patch_type))
		{
			ret = pPatchDb->fPatch_flow(phydev, pPatchDb->table[i].patch.flow_id);
			if (ret < 0)
			{
				printf("id:%u patch-%u failed. ret:0x%X\n", i, patch_type, ret);
				return ret;
			};
		}
		else
		{
			break;
		}
	}

	return 0;
}

void rtl8261n()
{
	printf("rtl8261n\n");
	struct phy_device *phydev = malloc(sizeof(struct phy_device));
	phydev->f = fopen("rtl8261n.bin", "wb");

	phy_patch_rtl8261n_db_init(phydev, &phydev->patch);

	phy_patch(phydev);

	fclose(phydev->f);
	free(phydev->patch);
	free(phydev);
}

// initialize chip in low power consumption mode and supported max cable length will downgrade to 50M
void rtl8261n_lp()
{
	printf("rtl8261n_lp\n");
	struct phy_device *phydev = malloc(sizeof(struct phy_device));
	phydev->f = fopen("rtl8261n_lp.bin", "wb");

	phy_patch_rtl8261n_lp_db_init(phydev, &phydev->patch);

	phy_patch(phydev);

	fclose(phydev->f);
	free(phydev->patch);
	free(phydev);
}

void rtl8264b()
{
	printf("rtl8264b\n");
	struct phy_device *phydev = malloc(sizeof(struct phy_device));
	phydev->f = fopen("rtl8264b.bin", "wb");

	phy_patch_rtl8264b_db_init(phydev, &phydev->patch);

	phy_patch(phydev);

	fclose(phydev->f);
	free(phydev->patch);
	free(phydev);
}

int main()
{
	rtl8261n();
	rtl8261n_lp();
	rtl8264b();

	return 0;
}
