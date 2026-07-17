QT += widgets multimedia network

CONFIG += c++17

# You can make your code fail to compile if it uses deprecated APIs.
# In order to do so, uncomment the following line.
#DEFINES += QT_DISABLE_DEPRECATED_BEFORE=0x060000    # disables all the APIs deprecated before Qt 6.0.0

ANDROID_PACKAGE_SOURCE_DIR = $$PWD/android

SOURCES += \
    CxConfigSettingDialog.cpp \
    CxConfirm2ShareDialog.cpp \
    CxConfirmInformationDialog.cpp \
    CxDataManager.cpp \
    CxDragListWidget.cpp \
    CxFullScreenShowImage.cpp \
    CxIniConfigManager.cpp \
    CxTest.cpp \
    CxUserInformattionItem.cpp \
    database.cpp \
    main.cpp \
    CxHome.cpp \
    session.cpp \
    sqlite3.c \
    uv_tangent_demo.cpp

HEADERS += \
    CxConfigSettingDialog.h \
    CxConfirm2ShareDialog.h \
    CxConfirmInformationDialog.h \
    CxDataManager.h \
    CxDragListWidget.h \
    CxFullScreenShowImage.h \
    CxHome.h \
    CxIniConfigManager.h \
    CxTest.h \
    CxUserInformattionItem.h \
    database.h \
    ringbuffer.hpp \
    session.h \
    sqlite3.h \
    uv_tangent_demo.h

FORMS += \
    CxConfigSettingDialog.ui \
    CxConfirm2ShareDialog.ui \
    CxConfirmInformationDialog.ui \
    CxDataManager.ui \
    CxDragListWidget.ui \
    CxHome.ui \
    CxTest.ui \
    CxUserInformattionItem.ui

# Default rules for deployment.
qnx: target.path = /tmp/$${TARGET}/bin
else: unix:!android: target.path = /opt/$${TARGET}/bin
!isEmpty(target.path): INSTALLS += target

DISTFILES += \
    android/AndroidManifest.xml \
    android/build.gradle \
    android/src/org/androidsmarthomemanager/src/Home.java \
    android/res/values/libs.xml \
    android/res/xml/qtprovider_paths.xml

contains(ANDROID_TARGET_ARCH,arm64-v8a) {
    ANDROID_PACKAGE_SOURCE_DIR = \
        $$PWD/android
}
