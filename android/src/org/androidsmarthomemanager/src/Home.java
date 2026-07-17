package org.androidsmarthomemanager.src;

import android.app.Activity;
import android.content.ComponentName;
import android.content.ContentResolver;
import android.content.ContentValues;
import android.content.Intent;
import android.database.Cursor;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.os.Environment;
import android.provider.MediaStore;
import android.util.Log;
import android.webkit.MimeTypeMap;

import androidx.core.content.FileProvider;

import org.qtproject.qt.android.bindings.QtActivity;

import java.io.BufferedInputStream;
import java.io.File;
import java.io.FileInputStream;
import java.io.IOException;
import java.io.OutputStream;
import java.text.SimpleDateFormat;
import java.util.ArrayList;
import java.util.Date;
import java.util.Locale;

public class Home extends QtActivity {

    private static final int REQUEST_CAMERA = 1001;
    private static String sLastPhotoPath = "";

    // ===== 1. 被 C++ 调用：打开相机 =====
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

    // ===== 2. 多图分享给微信（MediaStore 方案，解决华为/小米权限问题）=====
    public boolean shareMultiImageToWeChat(String[] paths) {
        if (paths == null || paths.length == 0) {
            Log.e("MyActivity", "多图分享：路径为空");
            return false;
        }

        ArrayList<Uri> uriList = new ArrayList<>();
        ContentResolver resolver = getContentResolver();

        for (String path : paths) {
            File file = new File(path);
            if (!file.exists()) {
                Log.w("MyActivity", "图片不存在，跳过：" + path);
                continue;
            }

            ContentValues values = new ContentValues();
            values.put(MediaStore.Images.Media.DISPLAY_NAME, file.getName());
            values.put(MediaStore.Images.Media.MIME_TYPE, getMimeType(file));

            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.Q) {
                values.put(MediaStore.Images.Media.RELATIVE_PATH,
                        Environment.DIRECTORY_PICTURES + "/MyAppTemp");
                values.put(MediaStore.Images.Media.IS_PENDING, 1);
            }

            Uri uri = resolver.insert(MediaStore.Images.Media.EXTERNAL_CONTENT_URI, values);
            if (uri == null) {
                Log.e("MyActivity", "插入 MediaStore 失败：" + path);
                continue;
            }

            // ✅ 兼容写法，不用 Files.readAllBytes
            try (OutputStream os = resolver.openOutputStream(uri);
                 BufferedInputStream bis = new BufferedInputStream(new FileInputStream(file))) {
                byte[] buffer = new byte[8192];
                int len;
                while ((len = bis.read(buffer)) != -1) {
                    os.write(buffer, 0, len);
                }
            } catch (IOException e) {
                Log.e("MyActivity", "写入图片失败", e);
                continue;
            }

            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.Q) {
                values.clear();
                values.put(MediaStore.Images.Media.IS_PENDING, 0);
                resolver.update(uri, values, null, null);
            }

            uriList.add(uri);
            Log.d("MyActivity", "✅ MediaStore Uri: " + uri);
        }

        if (uriList.isEmpty()) {
            Log.e("MyActivity", "没有可用的图片，放弃分享");
            return false;
        }

        Intent intent = new Intent(Intent.ACTION_SEND_MULTIPLE);
        intent.setType("image/*");
        intent.putParcelableArrayListExtra(Intent.EXTRA_STREAM, uriList);
        intent.addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION);

        intent.setComponent(new ComponentName(
                "com.tencent.mm",
                "com.tencent.mm.ui.tools.ShareImgUI"
        ));

        try {
            startActivity(intent);
            Log.d("MyActivity", "✅ 启动微信多图分享，共 " + uriList.size() + " 张");
            return true;
        } catch (Exception e) {
            Log.e("MyActivity", "多图分享失败", e);
            return false;
        }
    }

    // ===== 3. 单图分享给微信 =====
    public boolean shareImageToWeChat(String imagePath) {
        try {
            File file = new File(imagePath);
            if (!file.exists()) {
                Log.e("MyActivity", "分享图片不存在: " + imagePath);
                return false;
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

            intent.setComponent(new ComponentName(
                    "com.tencent.mm",
                    "com.tencent.mm.ui.tools.ShareImgUI"
            ));

            startActivity(intent);
            Log.d("MyActivity", "✅ 启动微信分享: " + imagePath);
            return true;

        } catch (Exception e) {
            Log.e("MyActivity", "shareImageToWeChat 失败", e);
            return false;
        }
    }

    // ===== 4. 创建照片文件 =====
    private File createImageFile() {
        try {
            String time = new SimpleDateFormat("yyyyMMdd_HHmmss", Locale.US).format(new Date());
            File dir = getExternalFilesDir(Environment.DIRECTORY_PICTURES);
            if (dir == null) {
                Log.e("MyActivity", "外部存储不可用");
                return null;
            }
            File file = new File(dir, "IMG_" + time + ".jpg");
            sLastPhotoPath = file.getAbsolutePath();
            return file;
        } catch (Exception e) {
            Log.e("MyActivity", "createImageFile 失败", e);
            return null;
        }
    }

    // ===== 5. 相机回调 =====
    @Override
    protected void onActivityResult(int requestCode, int resultCode, Intent data) {
        super.onActivityResult(requestCode, resultCode, data);

        if (requestCode == REQUEST_CAMERA) {
            if (resultCode == Activity.RESULT_OK) {
                Log.d("MyActivity", "✅ 拍照成功: " + sLastPhotoPath);
                notifyQtPhotoReady(sLastPhotoPath);
            } else {
                Log.w("MyActivity", "拍照取消或失败");
            }
        }
    }

    // ===== 6. 回传 C++ =====
    private static native void notifyQtPhotoReady(String path);

    // ===== 7. 工具：获取 MIME 类型 =====
    private String getMimeType(File file) {
        String type = null;
        String extension = MimeTypeMap.getFileExtensionFromUrl(file.toURI().toString());
        if (extension != null) {
            type = MimeTypeMap.getSingleton().getMimeTypeFromExtension(extension);
        }
        return type != null ? type : "image/*";
    }
}