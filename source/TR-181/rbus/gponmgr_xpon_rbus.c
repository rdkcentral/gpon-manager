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
 * @file gponmgr_xpon_rbus.c
 * @brief Owns the RBUS handle for the Device.XPON provider.
 */

#include "gponmgr_xpon_rbus.h"
#include "tr181/gponmgr_xpon_tr181.h"
#include <pthread.h>

static pthread_mutex_t g_lifecycleMutex = PTHREAD_MUTEX_INITIALIZER;   /* Serializes Init/Close. */
static rbusHandle_t g_handle;                                          /* NULL when closed. */

/** @brief See gponmgr_xpon_rbus.h. */
int GponMgrXponRbus_Init(void)
{
    rbusError_t result;

    pthread_mutex_lock(&g_lifecycleMutex);
    if (g_handle)
    {
        pthread_mutex_unlock(&g_lifecycleMutex);
        return RBUS_ERROR_SUCCESS;
    }

    result = rbus_open(&g_handle, "GponManager.XPON");
    if (result == RBUS_ERROR_SUCCESS)
    {
        result = GponMgrXponTr181_Init(g_handle);
        if (result != RBUS_ERROR_SUCCESS)
        {
            GponMgrXponTr181_Close();
            rbus_close(g_handle);
            g_handle = NULL;
        }
    }
    else
        g_handle = NULL;

    pthread_mutex_unlock(&g_lifecycleMutex);
    return result;
}

/** @brief See gponmgr_xpon_rbus.h. */
void GponMgrXponRbus_Close(void)
{
    pthread_mutex_lock(&g_lifecycleMutex);
    if (g_handle)
    {
        GponMgrXponTr181_Close();
        rbus_close(g_handle);
        g_handle = NULL;
    }
    pthread_mutex_unlock(&g_lifecycleMutex);
}