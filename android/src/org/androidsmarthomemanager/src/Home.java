package org.androidsmarthomemanager.src;

import org.qtproject.qt.android.bindings.QtActivity;
import android.content.Intent;
import android.net.Uri;
import android.os.Environment;
import android.provider.MediaStore;
import android.util.Log;
import android.content.ComponentName;
import androidx.core.content.FileProvider;

import java.io.File;
import java.text.SimpleDateFormat;
import java.util.Date;
import java.util.ArrayList;  // ✅ 新增这个 import
import android.content.ActivityNotFoundException;

public class Home extends QtActivity {

    private static final int REQUEST_CAMERA = 1001;
    private static String sLastPhotoPath = "";

    // ===== 1. 被 C++ 调用 =====
    public void openCamera() {
        try {
            Intent intent = new Intent(MediaStore.ACTION_IMAGE_CAPTURE);

            File photoFile = createImageFile();
            if (photoFile == null) {
                Log.e("MyActivity", "创建照片文件失败");
                return;
            }

            Uri uri = FileProvider.getUriForFile(
                    this,
                    getPackageName() + ".qtprovider",
                    photoFile
            );

            intent.putExtra(MediaStore.EXTRA_OUTPUT, uri);
            intent.addFlags(Intent.FLAG_GRANT_WRITE_URI_PERMISSION);
            startActivityForResult(intent, REQUEST_CAMERA);

            Log.d("MyActivity", "✅ 系统相机已启动");

        } catch (Exception e) {
            Log.e("MyActivity", "openCamera 失败", e);
        }
    }






// ===== 多图分享给微信好友 =====
public void shareMultiImageToWeChat(String[] paths) {
    try {
        if (paths == null || paths.length == 0) {
            Log.e("MyActivity", "多图分享：路径为空");
            return;
        }

        // 1. 把所有图片路径转成 FileProvider 的 Uri
        ArrayList<Uri> uriList = new ArrayList<>();
        for (String path : paths) {
            File file = new File(path);
            if (!file.exists()) {
                Log.w("MyActivity", "图片不存在，跳过：" + path);
                continue;
            }
            Uri uri = FileProvider.getUriForFile(
                    this,
                    getPackageName() + ".qtprovider",
                    file
            );
            uriList.add(uri);
        }

        if (uriList.isEmpty()) {
            Log.e("MyActivity", "没有可用的图片，放弃分享");
            return;
        }

        // 2. 核心：多图必须用 ACTION_SEND_MULTIPLE
        Intent intent = new Intent(Intent.ACTION_SEND_MULTIPLE);
        intent.setType("image/*");
        // 多图的 Extra 必须是 ArrayList<Uri>
        intent.putParcelableArrayListExtra(Intent.EXTRA_STREAM, uriList);
        intent.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);

        // 3. 尝试直跳微信好友（多图直跳成功率比单张低，失败自动降级）
        intent.setComponent(new ComponentName(
                "com.tencent.mm",
                "com.tencent.mm.ui.tools.ShareImgUI"
        ));

        try {
            startActivity(intent);
            Log.d("MyActivity", "✅ 启动微信多图分享，共 " + uriList.size() + " 张");
        } catch (ActivityNotFoundException e) {
            // 直跳被拦，自动弹系统选择器让用户选微信
            Intent chooser = Intent.createChooser(intent, "分享多张图片");
            startActivity(chooser);
        }

    } catch (Exception e) {
        Log.e("MyActivity", "多图分享失败", e);
    }
}
    // ===== 5. 分享图片给微信好友（系统 ACTION_SEND）=====
    public void shareImageToWeChat(String imagePath) {
        try {
            File file = new File(imagePath);
            if (!file.exists()) {
                Log.e("MyActivity", "分享图片不存在: " + imagePath);
                return;
            }

            Uri uri = FileProvider.getUriForFile(
                    this,
                    getPackageName() + ".qtprovider",
                    file
            );

            Intent intent = new Intent(Intent.ACTION_SEND);
            intent.setType("image/*");
            intent.putExtra(Intent.EXTRA_STREAM, uri);
            intent.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);

            // 直跳微信好友
            intent.setComponent(new ComponentName(
                    "com.tencent.mm",
                    "com.tencent.mm.ui.tools.ShareImgUI"
            ));

            startActivity(intent);
            Log.d("MyActivity", "✅ 启动微信分享: " + imagePath);

        } catch (Exception e) {
            Log.e("MyActivity", "shareImageToWeChat 失败", e);
        }
    }

    // ===== 2. 创建照片文件 =====
    private File createImageFile() {
        try {
            String time = new SimpleDateFormat("yyyyMMdd_HHmmss").format(new Date());
            File dir = getExternalFilesDir(Environment.DIRECTORY_PICTURES);
            File file = new File(dir, "IMG_" + time + ".jpg");
            sLastPhotoPath = file.getAbsolutePath(); // ✅ 保存路径
            return file;
        } catch (Exception e) {
            Log.e("MyActivity", "createImageFile 失败", e);
            return null;
        }
    }

    // ===== 3. 相机回调 =====
    @Override
    protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        super.onActivityResult(requestCode, resultCode, data);

        if (requestCode == REQUEST_CAMERA) {
            if (resultCode == RESULT_OK) {
                Log.d("MyActivity", "✅ 拍照成功: " + sLastPhotoPath);
                notifyQtPhotoReady(sLastPhotoPath);
            } else {
                Log.w("MyActivity", "拍照取消或失败");
            }
        }
    }







    // ===== 4. 回传 C++ =====
    private static native void notifyQtPhotoReady(String path);
}