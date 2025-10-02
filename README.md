Here's comprehensive documentation with all commands from creating a React Native project to release, perfect for your README.md file:

# React Native Project Setup & Deployment Guide

## Table of Contents
- [Prerequisites](#prerequisites)
- [Project Creation](#project-creation)
- [Development Setup](#development-setup)
- [Running the App](#running-the-app)
- [Building for Production](#building-for-production)
- [Troubleshooting](#troubleshooting)

## Prerequisites

### System Requirements
- Node.js 16.x or newer
- Java JDK 11 or 17
- Android Studio
- Android SDK
- Watchman (recommended for macOS)

### Environment Setup
```bash
# Install React Native CLI
npm install -g @react-native-community/cli

# Check environment setup
npx react-native doctor
```

## Project Creation

### Create New Project
```bash
# Create new React Native project
npx react-native init MediKnifeApp

# Navigate to project directory
cd MediKnifeApp
```

### Initialize Git Repository
```bash
git init
git add .
git commit -m "Initial React Native project setup"
```

## Development Setup

### Install Dependencies
```bash
# Install core navigation dependencies
npm install @react-navigation/native @react-navigation/stack
npm install react-native-screens react-native-safe-area-context

# Install additional common libraries
npm install react-native-ble-plx
npm install react-native-gesture-handler
npm install react-native-vector-icons

# Link native dependencies (for React Native < 0.60)
npx react-native link

# Install iOS dependencies (macOS only)
cd ios && pod install && cd ..
```

### Android Setup
```bash
# Create local properties file
echo "sdk.dir=$HOME/Android/Sdk" > android/local.properties

# Verify Android setup
npx react-native doctor --fix-android
```

## Running the App

### Development Mode
```bash
# Start Metro bundler
npx react-native start

# In separate terminal - Run on Android
npx react-native run-android

# Run on iOS (macOS only)
npx react-native run-ios
```

### Alternative Run Commands
```bash
# Run with specific device
npx react-native run-android --deviceId=your_device_id

# Run with variant
npx react-native run-android --variant=release

# Reset and run
npx react-native start --reset-cache
npx react-native run-android
```

## Building for Production

### Android Release Build

#### Generate Keystore (First Time Only)
```bash
# Create signing key
keytool -genkey -v -keystore mediKnife-release-key.keystore -alias mediKnife-key-alias -keyalg RSA -keysize 2048 -validity 10000

# Move keystore to android/app directory
mv mediKnife-release-key.keystore android/app/
```

#### Configure Gradle Signing
Add to `android/gradle.properties`:
```properties
MEDIKNIFE_RELEASE_STORE_FILE=mediKnife-release-key.keystore
MEDIKNIFE_RELEASE_KEY_ALIAS=mediKnife-key-alias
MEDIKNIFE_RELEASE_STORE_PASSWORD=your_password
MEDIKNIFE_RELEASE_KEY_PASSWORD=your_password
```

Add signing config to `android/app/build.gradle`:
```gradle
android {
    signingConfigs {
        release {
            storeFile file(MEDIKNIFE_RELEASE_STORE_FILE)
            storePassword MEDIKNIFE_RELEASE_STORE_PASSWORD
            keyAlias MEDIKNIFE_RELEASE_KEY_ALIAS
            keyPassword MEDIKNIFE_RELEASE_KEY_PASSWORD
        }
    }
    buildTypes {
        release {
            signingConfig signingConfigs.release
        }
    }
}
```

#### Build Commands
```bash
# Navigate to Android directory
cd android

# Clean build
./gradlew clean

# Build debug APK
./gradlew assembleDebug

# Build release APK
./gradlew assembleRelease

# Build release App Bundle (for Play Store)
./gradlew bundleRelease

# Build with specific variant
./gradlew assembleRelease
```

### Install and Test Release Build
```bash
# Install release APK on connected device
adb install android/app/build/outputs/apk/release/app-release.apk

# Install with specific device
adb -s device_id install android/app/build/outputs/apk/release/app-release.apk

# Uninstall previous version first
adb uninstall com.mediknifeapp
adb install android/app/build/outputs/apk/release/app-release.apk
```

## Development Workflow

### Common Development Commands
```bash
# Start development server
npx react-native start

# Run on Android with log
npx react-native run-android
npx react-native log-android

# Run on iOS with log (macOS)
npx react-native run-ios
npx react-native log-ios

# Clear caches and reset
npx react-native clean
npm start -- --reset-cache
```

### Dependency Management
```bash
# Add new package
npm install package-name

# Remove package
npm uninstall package-name

# Update all dependencies
npm update

# Audit dependencies
npm audit
npm audit fix
```

## Testing & Quality Assurance

### Code Quality
```bash
# ESLint check
npx eslint .

# ESLint with auto-fix
npx eslint . --fix

# TypeScript check (if using TypeScript)
npx tsc --noEmit
```

### Build Verification
```bash
# Check bundle size
npx react-native bundle --platform android --dev false --entry-file index.js --bundle-output android-bundle.js --assets-dest android-assets

# Verify APK
aapt dump badging android/app/build/outputs/apk/release/app-release.apk
```

## Troubleshooting Commands

### Common Issues Resolution
```bash
# Clean and rebuild
cd android && ./gradlew clean && cd ..
npx react-native run-android

# Reset Metro cache
npx react-native start --reset-cache

# Clear watchman (macOS)
watchman watch-del-all

# Reinstall node modules
rm -rf node_modules
npm install

# Fix Android build issues
cd android
./gradlew clean
./gradlew assembleDebug
cd ..

# Check React Native environment
npx react-native info
npx react-native doctor
```

### Debugging Commands
```bash
# Android logs
adb logcat | findstr "ReactNative"

# Specific device logs
adb -s device_id logcat

# Clear device logs
adb logcat -c

# Check connected devices
adb devices
```

## Deployment Checklist

### Pre-Release Checklist
- [ ] Test on multiple Android versions
- [ ] Verify all features work in release mode
- [ ] Check app icons and splash screen
- [ ] Test on different screen sizes
- [ ] Verify permissions are properly requested
- [ ] Check app performance and memory usage
- [ ] Test offline functionality
- [ ] Validate all external API calls

### Release Commands Summary
```bash
# Full release build process
cd android
./gradlew clean
./gradlew assembleRelease
cd ..

# Verify APK
adb install android/app/build/outputs/apk/release/app-release.apk

# Test release build
adb shell am start -n com.mediknifeapp/.MainActivity
```

## File Structure Reference
```
MediKnifeApp/
├── android/                 # Android native code
├── ios/                    # iOS native code (macOS only)
├── src/                    # React Native source code
├── assets/                 # Images, fonts, etc.
├── package.json           # Dependencies and scripts
└── README.md              # Project documentation
```

## Useful Scripts for package.json
```json
{
  "scripts": {
    "android": "react-native run-android",
    "ios": "react-native run-ios",
    "start": "react-native start",
    "clean": "react-native clean",
    "build:android": "cd android && ./gradlew assembleRelease",
    "build:android:clean": "cd android && ./gradlew clean assembleRelease",
    "install:release": "adb install android/app/build/outputs/apk/release/app-release.apk",
    "log:android": "react-native log-android"
  }
}
```

This comprehensive guide covers the complete lifecycle from project creation to production release. You can copy this directly into your README.md file and customize it for your specific project needs.
