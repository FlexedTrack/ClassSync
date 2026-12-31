import Constants from 'expo-constants';

const host = Constants.expoConfig?.hostUri?.split(':')[0] || 'localhost';
const API_URL = process.env.EXPO_PUBLIC_API_URL || `http://${host}:8080`;
const TIMEOUT_MS = 10000;

let token = null;
let handleSessionExpired = () => {};
export const onSessionExpired = handler => { handleSessionExpired = handler; };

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
  }
  token = null;
}

export async function getClasses() {
  const data = await request('GET', '/api/classes');
  return data.classes.map(fromServer);
}

export async function saveClass(item) {
  const data = item.id
    ? await request('PUT', `/api/classes/${item.id}`, toServer(item))
    : await request('POST', '/api/classes', toServer(item));
  return fromServer(data.class);
}

export const deleteClass = id => request('DELETE', `/api/classes/${id}`);

const DAY_NAMES = {
  Mon: 'Monday', Tue: 'Tuesday', Wed: 'Wednesday', Thu: 'Thursday', Fri: 'Friday', Sat: 'Saturday', Sun: 'Sunday',
};
const twoDigits = number => String(number).padStart(2, '0');

export function toMinutes(time) {
  const [clock, half] = time.split(' ');
  const [hours, minutes] = clock.split(':').map(Number);
  return (hours % 12 + (half === 'PM' ? 12 : 0)) * 60 + minutes;
}

function to24Hour(time) {
  const total = toMinutes(time);
  return `${twoDigits(Math.floor(total / 60))}:${twoDigits(total % 60)}`;
}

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
    instructor: item.instructor,
    notes: item.notes,
    meetings: item.days.map(day => ({
      day: DAY_NAMES[day], start_time: to24Hour(item.start), end_time: to24Hour(item.end),
    })),
  };
}

function fromServer(info) {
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
