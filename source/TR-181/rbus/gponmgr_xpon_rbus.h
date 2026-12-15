/*
 * If not stated otherwise in this file or this component's LICENSE file the
 * following copyright and licenses apply:
 *
 * Copyright 2025 RDK Management
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 * http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

/**
 * @file gponmgr_xpon_rbus.h
 * @brief RBUS connection for the BBF Device.XPON provider.
 */

#ifndef GPONMGR_XPON_RBUS_H
#define GPONMGR_XPON_RBUS_H

/**
 * @brief Open the "GponManager.XPON" RBUS handle and register Device.XPON.
 *
 * Safe to call again once initialized. On failure, nothing stays registered.
 *
 * @return RBUS_ERROR_SUCCESS or an RBUS error code.
 */
int GponMgrXponRbus_Init(void);

/**
 * @brief Unregister Device.XPON and close the RBUS handle. Safe if not initialized.
 */
void GponMgrXponRbus_Close(void);

/**
 * @brief Mark all cached Device.XPON HAL data stale so the next get reads the HAL.
 *
 * Implemented in tr181/gponmgr_xpon_tr181.c; declared here because this header
 * has no RBUS dependency. Call on ONU state changes. Safe with the DML lock held.
 */
void GponMgrXponTr181_InvalidateCache(void);

#endif
