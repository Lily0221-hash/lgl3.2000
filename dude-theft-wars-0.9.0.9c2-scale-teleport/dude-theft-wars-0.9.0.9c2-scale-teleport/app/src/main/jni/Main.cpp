#include <list>
#include <vector>
#include <string.h>
#include <pthread.h>
#include <thread>
#include <cstring>
#include <jni.h>
#include <unistd.h>
#include <fstream>
#include <iostream>
#include <dlfcn.h>
#include "Includes/Logger.h"
#include "Includes/obfuscate.h"
#include "Includes/Utils.h"
#include "KittyMemory/MemoryPatch.h"
#include "Menu/Setup.h"

//Target lib here
#define targetLibName OBFUSCATE("libil2cpp.so")

#include "Includes/Macros.h"

struct Vector3 {
	float x,y,z;
};

bool feature1, feature2, Teleport, Teleport2;
float ManAIScale = 1, PlayerPosX, PlayerPosY;
Vector3 PlayerPos2 = {187.7f, 0.7f, 161.5f};

// Hooking examples. Assuming you know how to write hook
void *(*get_transform)(void *instance);
void (*set_localscale)(void *transform, Vector3 scale);
void (*set_position)(void *transform, Vector3 pos);

void (*old_manaiupdate)(void *instance);
void manaiupdate(void *instance) {
    if (instance != NULL) {
		set_localscale(get_transform(instance), {ManAIScale,ManAIScale,ManAIScale});
    }
    return old_manaiupdate(instance);
}

void (*old_playercontrollerupdate)(void *instance);
void playercontrollerupdate(void *instance) {
    if (instance != NULL) {
		if (Teleport) {
			Teleport = false;
			set_position(get_transform(instance), {PlayerPosX, 1.0f, PlayerPosY});
		} else if (Teleport2) {
			Teleport2 = false;
			set_position(get_transform(instance), PlayerPos2);
		}
    }
    return old_playercontrollerupdate(instance);
}
// we will run our hacks in a new thread so our while loop doesn't block process main thread
void *hack_thread(void *) {
    LOGI(OBFUSCATE("pthread created"));

    //Check if target lib is loaded
    do {
        sleep(1);
    } while (!isLibraryLoaded(targetLibName));

    //Anti-lib rename
    /*
    do {
        sleep(1);
    } while (!isLibraryLoaded("libYOURNAME.so"));*/

    LOGI(OBFUSCATE("%s has been loaded"), (const char *) targetLibName);

#if defined(__aarch64__) 

#else 

	get_transform = (void *(*)(void *)) getAbsoluteAddress(targetLibName, 0x19FD88C);
	set_localscale= (void (*)(void *, Vector3)) getAbsoluteAddress(targetLibName, 0x1A07398);
	set_position= (void (*)(void *, Vector3)) getAbsoluteAddress(targetLibName, 0x1A066B8);
    HOOK_LIB("libil2cpp.so", "0x687324", manaiupdate, old_manaiupdate);
	HOOK_LIB("libil2cpp.so", "0x5543F4", playercontrollerupdate, old_playercontrollerupdate);

    LOGI(OBFUSCATE("Done"));
#endif

    //Anti-leech
    /*if (!iconValid || !initValid || !settingsValid) {
        //Bad function to make it crash
        sleep(5);
        int *p = 0;
        *p = 0;
    }*/

    return NULL;
}

// Do not change or translate the first text unless you know what you are doing
// Assigning feature numbers is optional. Without it, it will automatically count for you, starting from 0
// Assigned feature numbers can be like any numbers 1,3,200,10... instead in order 0,1,2,3,4,5...
// ButtonLink, Category, RichTextView and RichWebView is not counted. They can't have feature number assigned
// Toggle, ButtonOnOff and Checkbox can be switched on by default, if you add True_. Example: CheckBox_True_The Check Box
// To learn HTML, go to this page: https://www.w3schools.com/

jobjectArray GetFeatureList(JNIEnv *env, jobject context) {
    jobjectArray ret;

    const char *features[] = {
            OBFUSCATE("Category_The Category"), //Not counted
            OBFUSCATE("10_SeekBar_Man AI Scale_10_50"),
            OBFUSCATE("Category_Custom Teleport"), //Not counted
            OBFUSCATE("20_InputValue_Pos X"),
            OBFUSCATE("30_InputValue_Pos Y"),
            OBFUSCATE("40_Button_Teleport"),
            OBFUSCATE("Category_Teleport2"), //Not counted
            OBFUSCATE("50_Spinner_Location_OFF,Home,Gun Shop,Tree"),
            
    };

    //Now you dont have to manually update the number everytime;
    int Total_Feature = (sizeof features / sizeof features[0]);
    ret = (jobjectArray)
            env->NewObjectArray(Total_Feature, env->FindClass(OBFUSCATE("java/lang/String")),
                                env->NewStringUTF(""));

    for (int i = 0; i < Total_Feature; i++)
        env->SetObjectArrayElement(ret, i, env->NewStringUTF(features[i]));

    return (ret);
}

void Changes(JNIEnv *env, jclass clazz, jobject obj,
                                        jint featNum, jstring featName, jint value,
                                        jboolean boolean, jstring str) {

    LOGD(OBFUSCATE("Feature name: %d - %s | Value: = %d | Bool: = %d | Text: = %s"), featNum,
         env->GetStringUTFChars(featName, 0), value,
         boolean, str != NULL ? env->GetStringUTFChars(str, 0) : "");

    //BE CAREFUL NOT TO ACCIDENTLY REMOVE break;

    switch (featNum) {
        
        case 10:
			ManAIScale = (float)value/10.0f;
            break;
		case 20:
			PlayerPosX = value;
			break;
		case 30:
			PlayerPosY = value;
			break;
		case 40:
			Teleport = true;
			break;
		case 50:
			switch (value) {
				case 1:
					PlayerPos2 = {187.7f, 0.7f, 161.5f};
					break;
				case 2:
					PlayerPos2 = {17.4f, 0.67f, 98.83f};
					break;
				case 3:
					PlayerPos2 = {29.05f, 0.659f, 176.5f};
					break;
			}
			Teleport2 = value>0;
			break;
    }
}

__attribute__((constructor))
void lib_main() {
    // Create a new thread so it does not block the main thread, means the game would not freeze
    pthread_t ptid;
    pthread_create(&ptid, NULL, hack_thread, NULL);
}

int RegisterMenu(JNIEnv *env) {
    JNINativeMethod methods[] = {
            {OBFUSCATE("Icon"), OBFUSCATE("()Ljava/lang/String;"), reinterpret_cast<void *>(Icon)},
            {OBFUSCATE("IconWebViewData"),  OBFUSCATE("()Ljava/lang/String;"), reinterpret_cast<void *>(IconWebViewData)},
            {OBFUSCATE("IsGameLibLoaded"),  OBFUSCATE("()Z"), reinterpret_cast<void *>(isGameLibLoaded)},
            {OBFUSCATE("Init"),  OBFUSCATE("(Landroid/content/Context;Landroid/widget/TextView;Landroid/widget/TextView;)V"), reinterpret_cast<void *>(Init)},
            {OBFUSCATE("SettingsList"),  OBFUSCATE("()[Ljava/lang/String;"), reinterpret_cast<void *>(SettingsList)},
            {OBFUSCATE("GetFeatureList"),  OBFUSCATE("()[Ljava/lang/String;"), reinterpret_cast<void *>(GetFeatureList)},
    };

    jclass clazz = env->FindClass(OBFUSCATE("com/android/support/Menu"));
    if (!clazz)
        return JNI_ERR;
    if (env->RegisterNatives(clazz, methods, sizeof(methods) / sizeof(methods[0])) != 0)
        return JNI_ERR;
    return JNI_OK;
}

int RegisterPreferences(JNIEnv *env) {
    JNINativeMethod methods[] = {
            {OBFUSCATE("Changes"), OBFUSCATE("(Landroid/content/Context;ILjava/lang/String;IZLjava/lang/String;)V"), reinterpret_cast<void *>(Changes)},
    };
    jclass clazz = env->FindClass(OBFUSCATE("com/android/support/Preferences"));
    if (!clazz)
        return JNI_ERR;
    if (env->RegisterNatives(clazz, methods, sizeof(methods) / sizeof(methods[0])) != 0)
        return JNI_ERR;
    return JNI_OK;
}

int RegisterMain(JNIEnv *env) {
    JNINativeMethod methods[] = {
            {OBFUSCATE("CheckOverlayPermission"), OBFUSCATE("(Landroid/content/Context;)V"), reinterpret_cast<void *>(CheckOverlayPermission)},
    };
    jclass clazz = env->FindClass(OBFUSCATE("com/android/support/Main"));
    if (!clazz)
        return JNI_ERR;
    if (env->RegisterNatives(clazz, methods, sizeof(methods) / sizeof(methods[0])) != 0)
        return JNI_ERR;

    return JNI_OK;
}

extern "C"
JNIEXPORT jint JNICALL
JNI_OnLoad(JavaVM *vm, void *reserved) {
    JNIEnv *env;
    vm->GetEnv((void **) &env, JNI_VERSION_1_6);
    if (RegisterMenu(env) != 0)
        return JNI_ERR;
    if (RegisterPreferences(env) != 0)
        return JNI_ERR;
    if (RegisterMain(env) != 0)
        return JNI_ERR;
    return JNI_VERSION_1_6;
}
