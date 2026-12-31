# ClassSync — Expo frontend

A lightweight React Native / Expo implementation of the supplied ClassSync UI reference.

## Run it

1. Install Node.js (LTS).
2. In this folder, run:

   ```bash
   npm install
   npx expo install --fix
   npx expo start
   ```

3. Scan the QR code with Expo Go, or press `a` / `i` to launch an emulator.

## Included screens

- Login and sign-up
- Home dashboard
- Weekly schedule and list view
- Add class form
- Courses and profile placeholders

## Notes

- This is a frontend prototype. Login and sign-up validate the entered fields locally; they do not create real accounts.
- New classes are stored in React state and appear in the schedule during the current app session.
- Replace the sample student name, semester and sample courses with your own data.
- Connect authentication, course storage, reminders and university ID sign-in to a backend before production use.

## Main file

`App.js` contains the screens, navigation, shared class state and styles. The code is intentionally kept in one file to make the prototype easy to run and customize. You can split it into `screens/`, `components/` and `context/` later as the project grows.


## Expo SDK 58

This project targets Expo SDK 58, React Native 0.88, and React 19.3. Use Node.js 22.13 or newer.

Install dependencies and verify the SDK-compatible package versions with:

```bash
npm install
npx expo install --fix
npx expo-doctor
```

Start the project with `npm start`.


### SDK 58 doctor fixes

- Migrated the legacy `expo.splash` configuration to the `expo-splash-screen` config plugin.
- Added `expo-font`, the required peer dependency for `@expo/vector-icons`.

After extracting, run `npm install`, then `npx expo install --fix`, and `npx expo-doctor`.
