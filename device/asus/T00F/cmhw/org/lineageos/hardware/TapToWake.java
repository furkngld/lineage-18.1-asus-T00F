/*
 * Copyright (C) 2016 The CyanogenMod Project
 *               2018-2021 The LineageOS Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

package org.lineageos.hardware;

import org.lineageos.internal.util.FileUtils;

/**
 * Tap to wake API
 *
 * A device may support double tap to wake the screen while in sleep.
 */
public class TapToWake {

    private static final String DCLICK_PATH =
            "/sys/bus/i2c/devices/i2c-0/0-0020/input/input1/dclick_mode";

    /**
     * Whether device supports double tap to wake
     *
     * @return boolean Supported devices must return always true
     */
    public static boolean isSupported() {
        return FileUtils.isFileWritable(DCLICK_PATH);
    }

    /**
     * This method check whether the feature is enabled
     *
     * @return boolean Must be false if feature is not supported or
     * the feature is disabled; true in any other case.
     */
    public static boolean isEnabled() {
        return "1".equals(FileUtils.readOneLine(DCLICK_PATH));
    }

    /**
     * This method allows to enable/disable the feature
     *
     * @param state The new state
     * @return boolean Must be false if feature is not supported or
     * the operation failed; true in any other case.
     */
    public static boolean setEnabled(boolean state) {
        return FileUtils.writeLine(DCLICK_PATH, state ? "1" : "0");
    }
}
