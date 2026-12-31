// Everything the app needs from the backend (see backend/README.md).
import Constants from 'expo-constants';

// The backend runs on the same computer as Expo, so reuse the address Expo gave the phone.
// To use another server, set EXPO_PUBLIC_API_URL before running "npx expo start".
const host = Constants.expoConfig?.hostUri?.split(':')[0] || 'localhost';
const API_URL = process.env.EXPO_PUBLIC_API_URL || `http://${host}:8080`;
const TIMEOUT_MS = 10000;

// Proves who is logged in. Kept in memory, so closing the app logs the user out.
let token = null;
let handleSessionExpired = () => {};
export const onSessionExpired = handler => { handleSessionExpired = handler; };

// Sends one request. Throws an Error whose message can be shown to the user;
// error.status is the HTTP status, or undefined if the server was never reached.
async function request(method, path, body) {
  const headers = {};
  if (body) headers['Content-Type'] = 'application/json';
  if (token) headers.Authorization = `Bearer ${token}`;

  const controller = new AbortController();
  const timer = setTimeout(() => controller.abort(), TIMEOUT_MS);
  let status, data;
  try {
    const reply = await fetch(API_URL + path, {
      method, headers, body: body && JSON.stringify(body), signal: controller.signal,
    });
    status = reply.status;
    const text = await reply.text();
    data = text ? JSON.parse(text) : null;
  } catch {
    throw new Error(`Could not reach the server at ${API_URL}. Check that the backend is running and that your phone is on the same network.`);
  } finally {
    clearTimeout(timer);
  }

  if (status >= 400) {
    if (status === 401 && token) {
      token = null;
      handleSessionExpired();
    }
    const error = new Error(data?.error || 'Something went wrong on the server');
    error.status = status;
    throw error;
  }
  return data;
}

// --- Accounts ---

export async function logIn(email, password) {
  const data = await request('POST', '/api/auth/login', { email, password });
  token = data.token;
  return data.user;
}

export async function signUp(name, email, password) {
  const data = await request('POST', '/api/auth/register', { name, email, password });
  token = data.token;
  return data.user;
}

export async function logOut() {
  try {
    await request('POST', '/api/auth/logout');
  } catch {
    // Log out on this phone even if the server cannot be reached.
  }
  token = null;
}

// --- Classes ---

export async function getClasses() {
  const data = await request('GET', '/api/classes');
  return data.classes.map(fromServer);
}

// Adds the class, or replaces it when it already has an id.
export async function saveClass(item) {
  const data = item.id
    ? await request('PUT', `/api/classes/${item.id}`, toServer(item))
    : await request('POST', '/api/classes', toServer(item));
  return fromServer(data.class);
}

export const deleteClass = id => request('DELETE', `/api/classes/${id}`);

// --- Converting between the app's format and the backend's ---
// The app uses "Tue" and "01:30 PM"; the backend uses "Tuesday" and "13:30".

const DAY_NAMES = {
  Mon: 'Monday', Tue: 'Tuesday', Wed: 'Wednesday', Thu: 'Thursday', Fri: 'Friday', Sat: 'Saturday', Sun: 'Sunday',
};
const twoDigits = number => String(number).padStart(2, '0');

// "01:30 PM" -> 810 minutes after midnight
export function toMinutes(time) {
  const [clock, half] = time.split(' ');
  const [hours, minutes] = clock.split(':').map(Number);
  return (hours % 12 + (half === 'PM' ? 12 : 0)) * 60 + minutes;
}

// "01:30 PM" -> "13:30"
function to24Hour(time) {
  const total = toMinutes(time);
  return `${twoDigits(Math.floor(total / 60))}:${twoDigits(total % 60)}`;
}

// "13:30" -> "01:30 PM"
function to12Hour(time) {
  const [hours, minutes] = time.split(':').map(Number);
  return `${twoDigits(hours % 12 || 12)}:${twoDigits(minutes)} ${hours < 12 ? 'AM' : 'PM'}`;
}

function toServer(item) {
  return {
    course_name: item.name,
    course_code: item.code,
    location: item.location,
    color: item.color,
    // The app has no inputs for these two, but leaving them out would erase them.
    instructor: item.instructor,
    notes: item.notes,
    meetings: item.days.map(day => ({
      day: DAY_NAMES[day], start_time: to24Hour(item.start), end_time: to24Hour(item.end),
    })),
  };
}

function fromServer(info) {
  // The app gives a class the same time on each of its days, so the first meeting has it.
  const [first] = info.meetings;
  return {
    id: info.id,
    name: info.course_name,
    code: info.course_code,
    location: info.location,
    color: info.color,
    instructor: info.instructor,
    notes: info.notes,
    days: info.meetings.map(meeting => meeting.day.slice(0, 3)),
    start: to12Hour(first.start_time),
    end: to12Hour(first.end_time),
  };
}
