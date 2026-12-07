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
 * @file gponmgr_xpon_tr181.h
 * @brief BBF TR-181 Device.XPON data model served over RBUS.
 */

#ifndef GPONMGR_XPON_TR181_H
#define GPONMGR_XPON_TR181_H

#include <rbus.h>

/**
 * @brief Register all Device.XPON elements and table sync handlers.
 * @param handle Open RBUS handle.
 * @return RBUS_ERROR_SUCCESS or an RBUS error code.
 */
int GponMgrXponTr181_Init(rbusHandle_t handle);

/**
 * @brief Stop serving Device.XPON requests. Safe if not initialized.
 */
void GponMgrXponTr181_Close(void);

#endif
