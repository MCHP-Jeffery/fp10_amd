/*****************************************************************************
 * Copyright (C) 2023 Advanced Micro Devices, Inc. All rights reserved.
 ******************************************************************************
 */

#ifndef __EC_VERSION_H__
#define __EC_VERSION_H__

#define FIX_ROM_LOCATION   0x000C0000   /* RO start from 0xB0000 with length 0x68000 */

#define EC_VERSION_STRING_IDX_MAX     7 /* The max index of the ec version string */

#define EC_VERSION_STRING_0_VALUE     "PHCM_1723_"         /* 0x2000: 10-bytes */
#define EC_VERSION_STRING_1_VALUE     "KoratPLUS"         /* 0x200A: 10-bytes */
#define EC_VERSION_STRING_2_VALUE     "2025-12-09"         /* 0x2014: 10-bytes */
#define EC_VERSION_STRING_3_VALUE     "0.0.A"              /* 0x201E:  5-bytes */
#define EC_VERSION_STRING_4_VALUE     "7321 "              /* 0x2023:  5-bytes */
#define EC_VERSION_STRING_5_VALUE     "."           /* 0x2028:  Repository Version; Local changes flag(*|.) */
#define EC_VERSION_STRING_6_VALUE     "152526"             /*          Build time */
#define EC_VERSION_STRING_7_VALUE     "66fb2a33018a349d34aff0fdd8b2e1e85c45d2b0" /* VERSION SHA1SUM */
#define EC_VERSION_U32_MAGIC          0xD22E0465ul         /* uint32_t magic of SHA1SUM */


#define VERSION_STR(a)                EC_VERSION_STRING_##a##_VALUE
#define VERSION_CHAR(a, b)            *( ((const char *)VERSION_STR(a)) + b )

bool ec_version_checkEcFwVersion(void);
uint8_t ec_version_stringGet(uint8_t ui8String, uint8_t *pui8Buffer, uint8_t ui8Length);
#endif /* __EC_VERSION_H__ */

