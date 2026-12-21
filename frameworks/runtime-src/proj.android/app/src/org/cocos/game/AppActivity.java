/****************************************************************************
 Copyright (c) 2008-2010 Ricardo Quesada
 Copyright (c) 2010-2016 cocos2d-x.org
 Copyright (c) 2013-2016 Chukong Technologies Inc.
 Copyright (c) 2017-2018 Xiamen Yaji Software Co., Ltd.

 http://www.cocos2d-x.org

 Permission is hereby granted, free of charge, to any person obtaining a copy
 of this software and associated documentation files (the "Software"), to deal
 in the Software without restriction, including without limitation the rights
 to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 copies of the Software, and to permit persons to whom the Software is
 furnished to do so, subject to the following conditions:

 The above copyright notice and this permission notice shall be included in
 all copies or substantial portions of the Software.

 THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 THE SOFTWARE.
 ****************************************************************************/
package org.cocos.game;

import android.os.Bundle;
import android.os.Environment;
import android.os.Process;
import org.cocos.lib.CocosActivity;

public class AppActivity extends CocosActivity {
    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.setEnableVirtualButton(false);
        super.onCreate(savedInstanceState);
        // Workaround in https://stackoverflow.com/questions/16283079/re-launch-of-activity-on-home-button-but-only-the-first-time/16447508
        if (!isTaskRoot()) {
            // Android launched another instance of the root activity into an existing task
            //  so just quietly finish and go away, dropping the user back into the activity
            //  at the top of the stack (ie: the last state of this task)
            // Don't need to finish it again since it's finished in super.onCreate .
            return;
        }

        // DO OTHER INITIALIZATION BELOW
        // Manually specify an adapter.
//        this.connectController(DRIVERTYPE_NIBIRU);
        // Nibiru SDK have already integrated with MOGA service.
        //this.connectController(DRIVERTYPE_MOGA);
//        this.connectController(DRIVERTYPE_OUYA);

        StorageBridge.bind(this, savedInstanceState);
    }

    public static String getSDCardPath() {
        boolean sdCardExist = Environment.getExternalStorageState()
                .equals(android.os.Environment.MEDIA_MOUNTED);
        if (sdCardExist)
            return Environment.getExternalStorageDirectory().toString();
        else
            return "";
    }

    public static void setActivityOrientation(int orientation) {
        sContext.setRequestedOrientation(orientation);
    }

    public static int getActivityOrientation() {
        return sContext.getRequestedOrientation();
    }

    /** Returns granted state only; use StorageBridge.requestPermission for an asynchronous request. */
    public static boolean getPermission(String permission) {
        return StorageBridge.hasPermission(permission);
    }

    @Override
    protected void onSaveInstanceState(Bundle state) {
        StorageBridge.saveState(state);
        super.onSaveInstanceState(state);
    }

    @Override
    public void onRequestPermissionsResult(int requestCode, String[] permissions, int[] grants) {
        if (!StorageBridge.onRequestPermissionsResult(requestCode, permissions, grants))
            super.onRequestPermissionsResult(requestCode, permissions, grants);
    }

    private boolean ownsGame() {
        return sContext == this && getRenderSurfaceView() != null && !isChangingConfigurations();
    }

    @Override
    public void finishAndRemoveTask() {
        if (!ownsGame() || isFinishing()) {
            super.finishAndRemoveTask();
            return;
        }

        // Native exit is final. Drain the engine before handing the task back
        // to Android, which can launch a successor before onDestroy runs.
        StorageBridge.unbind(this, true);
        getRenderSurfaceView().closeRenderHost(true);
        super.finishAndRemoveTask();
        Process.killProcess(Process.myPid());
    }

    @Override
    protected void onDestroy() {
        // A normal Activity.finish() also shuts down the process-wide game.
        final boolean exitGame = isFinishing() && ownsGame();
        StorageBridge.unbind(this, isFinishing());
        super.onDestroy();
        if (exitGame) Process.killProcess(Process.myPid());
    }
}
