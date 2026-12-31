import React, { createContext, useContext, useEffect, useMemo, useState } from 'react';
import {
  View, Text, TextInput, TouchableOpacity, ScrollView, SafeAreaView,
  StyleSheet, Platform, KeyboardAvoidingView, Alert
} from 'react-native';
import { NavigationContainer } from '@react-navigation/native';
import { createNativeStackNavigator } from '@react-navigation/native-stack';
import { createBottomTabNavigator } from '@react-navigation/bottom-tabs';
import { Ionicons } from '@expo/vector-icons';
import { StatusBar } from 'expo-status-bar';
import * as api from './api';

const C = {
  wine: '#920044', wineDark: '#390018', ink: '#202426', muted: '#777B7D',
  line: '#DADADA', bg: '#FAFAFA', white: '#FFFFFF',
  pink: '#F9DDE2', purple: '#D9A1E8', mauve: '#CC91AA', orange: '#F5A713',
};
const emptyProfile = { name: '', email: '', university: '', studentId: '', program: '' };
const AppData = createContext(null);
const useAppData = () => useContext(AppData);
const Stack = createNativeStackNavigator();
const Tab = createBottomTabNavigator();

function Icon({ name, size = 22, color = C.ink }) {
  return <Ionicons name={name} size={size} color={color} />;
}
function Field({ label, placeholder, value, onChangeText, icon, secureTextEntry, keyboardType }) {
  return <View style={s.fieldWrap}>
    {label ? <Text style={s.fieldLabel}>{label}</Text> : null}
    <View style={s.inputBox}>
      {icon ? <Icon name={icon} size={19} color="#555" /> : null}
      <TextInput
        style={s.input}
        placeholder={placeholder}
        placeholderTextColor="#929292"
        value={value}
        onChangeText={onChangeText}
        secureTextEntry={secureTextEntry}
        keyboardType={keyboardType || 'default'}
        autoCapitalize="none"
      />
    </View>
  </View>;
}
function PrimaryButton({ title, onPress, style, disabled }) {
  return <TouchableOpacity activeOpacity={0.85} onPress={onPress} disabled={disabled} style={[s.primaryBtn, style, disabled && { opacity: 0.6 }]}>
    <Text style={s.primaryBtnText}>{title}</Text>
  </TouchableOpacity>;
}
function OutlineButton({ title, onPress, icon }) {
  return <TouchableOpacity activeOpacity={0.8} onPress={onPress} style={s.outlineBtn}>
    {icon ? <Icon name={icon} size={18} /> : null}
    <Text style={s.outlineBtnText}>{title}</Text>
  </TouchableOpacity>;
}
function Logo({ compact = false }) {
  return <View style={[s.logo, compact && { width: 68, height: 68, borderRadius: 15 }]}>
    <Icon name="school-outline" size={compact ? 39 : 58} color={C.white} />
  </View>;
}
function AuthBackground() {
  return <>
    <View style={s.blobTop} />
    <View style={s.blobBottom} />
  </>;
}
function AuthLayout({ children }) {
  return <SafeAreaView style={s.authSafe}>
    <StatusBar style="dark" />
    <AuthBackground />
    <KeyboardAvoidingView style={{ flex: 1 }} behavior={Platform.OS === 'ios' ? 'padding' : undefined}>
      <ScrollView contentContainerStyle={s.authScroll} keyboardShouldPersistTaps="handled">{children}</ScrollView>
    </KeyboardAvoidingView>
  </SafeAreaView>;
}

function LoginScreen({ navigation }) {
  const [email, setEmail] = useState('');
  const [password, setPassword] = useState('');
  const [busy, setBusy] = useState(false);
  const { logIn } = useAppData();
  const login = async () => {
    if (!email.trim() || !password) return Alert.alert('Missing details', 'Enter your university email and password.');
    setBusy(true);
    try {
      await logIn(email.trim(), password);
    } catch (error) {
      Alert.alert('Could not log in', error.message);
      setBusy(false);
    }
  };
  return <AuthLayout>
    <View style={s.authContent}>
      <Logo />
      <Text style={s.brand}>ClassSync</Text>
      <Text style={s.tagline}>Plan  •  Schedule  •  Stay on Track</Text>
      <View style={s.authFields}>
        <Field placeholder="University Email" icon="mail-outline" value={email} onChangeText={setEmail} keyboardType="email-address" />
        <Field placeholder="Password" icon="lock-closed-outline" value={password} onChangeText={setPassword} secureTextEntry />
        <PrimaryButton title={busy ? 'Logging in...' : 'Log In'} onPress={login} disabled={busy} style={{ marginTop: 2 }} />
      </View>
      <View style={s.orRow}><View style={s.orLine}/><Text style={s.orText}>or</Text><View style={s.orLine}/></View>
      <OutlineButton title="Sign in with University ID" icon="id-card-outline" onPress={() => Alert.alert('University ID', 'University ID sign-in can be connected to your university authentication service.')} />
      <Text style={s.authFooter}>Don't have an account? <Text style={s.link} onPress={() => navigation.navigate('SignUp')}>Sign Up</Text></Text>
    </View>
  </AuthLayout>;
}

function SignUpScreen({ navigation }) {
  const [form, setForm] = useState({ name: '', email: '', university: '', id: '', password: '', confirm: '' });
  const [busy, setBusy] = useState(false);
  const { signUp } = useAppData();
  const set = (key, value) => setForm(old => ({ ...old, [key]: value }));
  const submit = async () => {
    if (Object.values(form).some(v => !v.trim())) return Alert.alert('Missing details', 'Please complete all fields.');
    if (form.password !== form.confirm) return Alert.alert('Password mismatch', 'Your passwords do not match.');
    setBusy(true);
    try {
      await signUp(form);
    } catch (error) {
      Alert.alert('Could not sign up', error.message);
      setBusy(false);
    }
  };
  return <AuthLayout>
    <View style={[s.authContent, { paddingTop: 52 }]}>
      <Logo />
      <Text style={s.brand}>ClassSync</Text>
      <Text style={s.tagline}>Plan  •  Schedule  •  Stay on Track</Text>
      <View style={[s.authFields, { marginTop: 24 }]}>
        <Field placeholder="Full Name" icon="person-outline" value={form.name} onChangeText={v => set('name', v)} />
        <Field placeholder="University Email" icon="mail-outline" value={form.email} onChangeText={v => set('email', v)} keyboardType="email-address" />
        <Field placeholder="University" icon="business-outline" value={form.university} onChangeText={v => set('university', v)} />
        <Field placeholder="University ID" icon="id-card-outline" value={form.id} onChangeText={v => set('id', v)} />
        <Field placeholder="Password" icon="lock-closed-outline" value={form.password} onChangeText={v => set('password', v)} secureTextEntry />
        <Field placeholder="Confirm Password" icon="shield-checkmark-outline" value={form.confirm} onChangeText={v => set('confirm', v)} secureTextEntry />
        <PrimaryButton title={busy ? 'Signing up...' : 'Sign up'} onPress={submit} disabled={busy} style={{ marginTop: 2 }} />
      </View>
      <View style={s.orRow}><View style={s.orLine}/><Text style={s.orText}>or</Text><View style={s.orLine}/></View>
      <OutlineButton title="Sign in with University ID" icon="id-card-outline" onPress={() => Alert.alert('University ID', 'Connect your university authentication service here.')} />
      <Text style={s.authFooter}>Already have an account? <Text style={s.link} onPress={() => navigation.navigate('Login')}>Log in</Text></Text>
    </View>
  </AuthLayout>;
}

function Header({ title, navigation }) {
  return <View style={s.pageHeader}>
    <TouchableOpacity onPress={() => navigation?.goBack()} style={s.backButton}><Icon name="chevron-back" size={28} /></TouchableOpacity>
    <Text style={s.pageTitle}>{title}</Text>
    <View style={{ width: 34 }} />
  </View>;
}
const days = ['Sun', 'Mon', 'Tue', 'Wed', 'Thu', 'Fri', 'Sat'];
const byStartTime = (a, b) => api.toMinutes(a.start) - api.toMinutes(b.start);
// The next class to start from now, looking up to a week ahead. Null if there are no classes.
function findNextClass(classes) {
  const now = new Date();
  const minutesNow = now.getHours() * 60 + now.getMinutes();
  for (let ahead = 0; ahead <= 7; ahead++) {
    const day = days[(now.getDay() + ahead) % 7];
    const [first] = classes
      .filter(c => c.days.includes(day) && (ahead > 0 || api.toMinutes(c.start) > minutesNow))
      .sort(byStartTime);
    if (first) return { ...first, when: ahead === 0 ? 'Today' : ahead === 1 ? 'Tomorrow' : day };
  }
  return null;
}
function HomeScreen({ navigation }) {
  const { classes, profile } = useAppData();
  const next = findNextClass(classes);
  return <SafeAreaView style={s.screen}>
    <StatusBar style="dark" />
    <ScrollView contentContainerStyle={s.homeScroll} showsVerticalScrollIndicator={false}>
      <View style={s.homeTop}>
        <View><Text style={s.greeting}>Hello, {profile.name.split(' ')[0]}</Text><Text style={s.semester}>Fall 2026</Text></View>
        <TouchableOpacity style={s.avatar} onPress={() => navigation.navigate('Profile')}><Icon name="person-outline" size={34}/></TouchableOpacity>
      </View>
      <View style={s.nextCard}>
        <View style={s.nextLabel}><Icon name="calendar-outline" size={18} color={C.white}/><Text style={s.nextLabelText}>Your Next Class</Text></View>
        {next ? <>
          <Text style={s.nextName}>{next.name}</Text>
          <View style={s.nextInfo}><Icon name="time-outline" color={C.white} size={17}/><Text style={s.nextInfoText}>{next.when}, {next.start} - {next.end}</Text></View>
          <View style={s.nextInfo}><Icon name="location-outline" color={C.white} size={18}/><Text style={s.nextInfoText}>{next.location}</Text></View>
        </> : <Text style={s.nextName}>No classes yet. Tap Add Class to create one.</Text>}
        <TouchableOpacity style={s.nextArrow} onPress={() => navigation.navigate('Schedule')}><Icon name="arrow-forward" color={C.white} size={23}/></TouchableOpacity>
      </View>
      <View style={s.quickGrid}>
        <QuickTile icon="calendar-outline" label="My Schedule" onPress={() => navigation.navigate('Schedule')} />
        <QuickTile icon="add-circle-outline" label="Add Class" onPress={() => navigation.navigate('AddClass')} />
        <QuickTile icon="book-outline" label="My Courses" onPress={() => navigation.navigate('Courses')} />
        <QuickTile icon="notifications-outline" label="Reminders" onPress={() => navigation.navigate('Reminders')} />
      </View>
    </ScrollView>
  </SafeAreaView>;
}
function QuickTile({ icon, label, onPress }) {
  return <TouchableOpacity style={s.quickTile} activeOpacity={0.8} onPress={onPress}>
    <Icon name={icon} size={34} color={C.wine}/>
    <Text style={s.quickLabel}>{label}</Text>
  </TouchableOpacity>;
}

const hours = [8, 9, 10, 11, 12, 13, 14, 15, 16, 17, 18];
// The day of the month for each day of this week, Sunday first.
function datesThisWeek() {
  const now = new Date();
  return days.map((_, i) => new Date(now.getFullYear(), now.getMonth(), now.getDate() - now.getDay() + i).getDate());
}
function ScheduleScreen({ navigation }) {
  const { classes } = useAppData();
  const [mode, setMode] = useState('Week');
  const [day, setDay] = useState(days[new Date().getDay()]);
  const dates = datesThisWeek();
  const selected = classes.filter(c => c.days.includes(day)).sort(byStartTime);
  return <SafeAreaView style={s.screen}>
    <StatusBar style="dark" />
    <Header title="My Schedule" navigation={navigation}/>
    <View style={s.segment}><TouchableOpacity onPress={() => setMode('Week')} style={[s.segmentSide, mode === 'Week' && s.segmentActive]}><Text style={[s.segmentText, mode === 'Week' && s.segmentTextActive]}>Week</Text></TouchableOpacity><TouchableOpacity onPress={() => setMode('List')} style={[s.segmentSide, mode === 'List' && s.segmentActive]}><Text style={[s.segmentText, mode === 'List' && s.segmentTextActive]}>List</Text></TouchableOpacity></View>
    <View style={s.daysRow}>{days.map((d, i) => <TouchableOpacity key={d} onPress={() => setDay(d)} style={s.dayCell}><Text style={[s.dayName, day === d && s.selectedDayText]}>{d}</Text><View style={[s.dateBubble, day === d && s.dateSelected]}><Text style={[s.dateText, day === d && s.dateSelectedText]}>{dates[i]}</Text></View></TouchableOpacity>)}</View>
    {mode === 'Week' ? <ScrollView style={s.timeline} contentContainerStyle={{ paddingBottom: 24 }}>
      {hours.map(hour => {
        const time = `${hour % 12 || 12}:00`;
        const event = selected.find(c => Math.floor(api.toMinutes(c.start) / 60) === hour);
        return <View key={hour} style={s.timeRow}><Text style={s.timeLabel}>{time}</Text><View style={s.timeTrack}>{event ? <TouchableOpacity style={[s.eventCard, { backgroundColor: event.color }]} onPress={() => Alert.alert(event.name, `${event.start} - ${event.end}\n${event.location}`)}><Text style={s.eventTitle}>{event.name}</Text><Text style={s.eventSub}>{event.start} - {event.end}</Text><Text style={s.eventSub}>{event.location}</Text></TouchableOpacity> : null}</View></View>;
      })}
    </ScrollView> : <ScrollView style={s.listView}>{selected.length ? selected.map(item => <View key={item.id} style={[s.listClass, { borderLeftColor: item.color }]}><Text style={s.eventTitle}>{item.name}</Text><Text style={s.eventSub}>{item.start} - {item.end}</Text><Text style={s.eventSub}>{item.location}</Text></View>) : <Text style={s.emptyText}>No classes scheduled for {day}.</Text>}</ScrollView>}
  </SafeAreaView>;
}

// Adds a class, or edits one when opened with navigate('AddClass', { item }).
function AddClassScreen({ navigation, route }) {
  const { saveClass } = useAppData();
  const editing = route.params?.item;
  const [name, setName] = useState(editing?.name ?? '');
  const [code, setCode] = useState(editing?.code ?? '');
  const [location, setLocation] = useState(editing?.location ?? '');
  const [selectedDays, setSelectedDays] = useState(editing?.days ?? ['Tue']);
  const [start, setStart] = useState(editing?.start ?? '10:00 AM');
  const [end, setEnd] = useState(editing?.end ?? '11:30 AM');
  const [openTime, setOpenTime] = useState(null);
  const [color, setColor] = useState(editing?.color ?? C.pink);
  const [busy, setBusy] = useState(false);
  const dayOptions = ['Mon', 'Tue', 'Wed', 'Thu', 'Fri', 'Sat', 'Sun'];
  const times = ['08:00 AM','09:00 AM','10:00 AM','11:00 AM','12:00 PM','01:00 PM','02:00 PM','03:00 PM','04:00 PM','05:00 PM'];
  const toggleDay = d => setSelectedDays(old => old.includes(d) ? old.filter(x => x !== d) : [...old, d]);
  const save = async () => {
    if (!name.trim() || !code.trim() || !location.trim() || !selectedDays.length) return Alert.alert('Missing details', 'Enter the course name, code, location and at least one day.');
    if (api.toMinutes(end) <= api.toMinutes(start)) return Alert.alert('Check the times', 'The end time must be later than the start time.');
    setBusy(true);
    try {
      await saveClass({ ...editing, name: name.trim(), code: code.trim(), location: location.trim(), days: selectedDays, start, end, color });
      Alert.alert(editing ? 'Class updated' : 'Class added', `${name.trim()} has been saved to your schedule.`, [{ text: 'OK', onPress: () => navigation.goBack() }]);
    } catch (error) {
      Alert.alert(error.status === 409 ? 'Time conflict' : 'Could not save the class', error.message);
    }
    setBusy(false);
  };
  return <SafeAreaView style={s.screen}>
    <StatusBar style="dark" />
    <Header title={editing ? 'Edit Class' : 'Add Class'} navigation={navigation}/>
    <KeyboardAvoidingView style={{ flex: 1 }} behavior={Platform.OS === 'ios' ? 'padding' : undefined}>
      <ScrollView contentContainerStyle={s.addScroll} keyboardShouldPersistTaps="handled">
        <Field label="Course Name" placeholder="e.g., Applications Development" value={name} onChangeText={setName}/>
        <Field label="Course Code" placeholder="e.g., SECJ3104" value={code} onChangeText={setCode}/>
        <View style={s.twoCols}>
          <View style={{ flex: 1.1 }}><Text style={s.fieldLabel}>Day(s)</Text><View style={s.pickerBox}><Text style={s.pickerValue}>{selectedDays.length ? selectedDays.join(', ') : 'Select days'}</Text><Icon name="chevron-down" size={18}/></View></View>
          <View style={{ flex: 1.5 }}><Text style={s.fieldLabel}>Time</Text><View style={s.pickerBox}><Text style={s.pickerValue}>{start} - {end}</Text><Icon name="chevron-down" size={18}/></View></View>
        </View>
        <View style={s.dayChoices}>{dayOptions.map(d => <TouchableOpacity key={d} onPress={() => toggleDay(d)} style={[s.dayChip, selectedDays.includes(d) && s.dayChipActive]}><Text style={[s.dayChipText, selectedDays.includes(d) && { color: C.white }]}>{d}</Text></TouchableOpacity>)}</View>
        <View style={s.twoCols}>
          <View style={{ flex: 1 }}>
            <Text style={s.fieldLabel}>Start time</Text>
            <TouchableOpacity style={s.pickerBox} onPress={() => setOpenTime(openTime === 'start' ? null : 'start')}>
              <Text style={s.pickerValue}>{start}</Text><Icon name="chevron-down" size={18}/>
            </TouchableOpacity>
            {openTime === 'start' ? <View style={s.timeOptions}>{times.map(t => <Text key={t} onPress={() => { setStart(t); setOpenTime(null); }} style={s.timeOption}>{t}</Text>)}</View> : null}
          </View>
          <View style={{ flex: 1 }}>
            <Text style={s.fieldLabel}>End time</Text>
            <TouchableOpacity style={s.pickerBox} onPress={() => setOpenTime(openTime === 'end' ? null : 'end')}>
              <Text style={s.pickerValue}>{end}</Text><Icon name="chevron-down" size={18}/>
            </TouchableOpacity>
            {openTime === 'end' ? <View style={s.timeOptions}>{times.map(t => <Text key={t} onPress={() => { setEnd(t); setOpenTime(null); }} style={s.timeOption}>{t}</Text>)}</View> : null}
          </View>
        </View>
        <Field label="Location" placeholder="e.g., Ground Floor - Room 11" icon="location-outline" value={location} onChangeText={setLocation}/>
        <Text style={[s.fieldLabel, { marginTop: 12 }]}>Color</Text>
        <View style={s.colorsRow}>{[C.pink, C.wine, '#A51DD1', C.orange].map(col => <TouchableOpacity key={col} onPress={() => setColor(col)} style={[s.colorOuter, color === col && s.colorOuterSelected]}><View style={[s.colorDot, { backgroundColor: col }]}/></TouchableOpacity>)}</View>
        <PrimaryButton title={busy ? 'Saving...' : editing ? 'Save Changes' : 'Add Class'} onPress={save} disabled={busy} style={{ marginTop: 26, marginBottom: 28 }}/>
      </ScrollView>
    </KeyboardAvoidingView>
  </SafeAreaView>;
}

function SectionHeading({ title, subtitle, right }) {
  return <View style={s.sectionHeading}><View style={{ flex: 1 }}><Text style={s.sectionTitle}>{title}</Text>{subtitle ? <Text style={s.sectionSubtitle}>{subtitle}</Text> : null}</View>{right}</View>;
}
function CoursesTab({ navigation }) {
  const { classes, deleteClass } = useAppData();
  const [search, setSearch] = useState('');
  const [expanded, setExpanded] = useState(null);
  const remove = async item => {
    try {
      await deleteClass(item.id);
    } catch (error) {
      Alert.alert('Could not delete the class', error.message);
    }
  };
  const confirmRemove = item => Alert.alert('Delete class', `Remove ${item.name} (${item.days.join(', ')}) from your schedule?`, [{ text: 'Cancel', style: 'cancel' }, { text: 'Delete', style: 'destructive', onPress: () => remove(item) }]);
  const courses = Object.values(classes.reduce((acc, item) => {
    const key = (item.code || item.name).toLowerCase();
    if (!acc[key]) acc[key] = { ...item, sessions: [] };
    acc[key].sessions.push(item);
    return acc;
  }, {})).filter(c => `${c.name} ${c.code}`.toLowerCase().includes(search.toLowerCase()));
  return <SafeAreaView style={s.screen}>
    <StatusBar style="dark" />
    <Header title="My Courses" navigation={navigation}/>
    <ScrollView contentContainerStyle={s.sectionScroll} showsVerticalScrollIndicator={false}>
      <SectionHeading title="Your courses" subtitle={`${courses.length} course${courses.length === 1 ? '' : 's'} in your schedule`} right={<TouchableOpacity style={s.smallIconButton} onPress={() => navigation.navigate('AddClass')}><Icon name="add" color={C.white} size={23}/></TouchableOpacity>}/>
      <View style={s.searchBox}><Icon name="search-outline" color={C.muted} size={19}/><TextInput value={search} onChangeText={setSearch} placeholder="Search courses or course codes" placeholderTextColor="#929292" style={s.searchInput}/></View>
      {courses.length ? courses.map(course => <View key={course.code || course.name} style={s.courseCard}>
        <TouchableOpacity style={s.courseCardTop} activeOpacity={0.8} onPress={() => setExpanded(expanded === (course.code || course.name) ? null : (course.code || course.name))}>
          <View style={[s.courseColor, { backgroundColor: course.color || C.pink }]}><Icon name="book-outline" size={22} color={C.wine}/></View>
          <View style={{ flex: 1 }}><Text style={s.courseName}>{course.name}</Text><Text style={s.courseCode}>{course.code}</Text></View>
          <View style={s.courseCount}><Text style={s.courseCountText}>{course.sessions.length} session{course.sessions.length === 1 ? '' : 's'}</Text></View>
          <Icon name={expanded === (course.code || course.name) ? 'chevron-up' : 'chevron-down'} color={C.muted} size={19}/>
        </TouchableOpacity>
        {expanded === (course.code || course.name) ? <View style={s.courseDetails}>
          <Text style={s.detailHeading}>CLASS SCHEDULE</Text>
          {course.sessions.map((session, index) => <View key={session.id || index} style={s.courseSession}><Icon name="calendar-outline" size={17} color={C.wine}/><View style={{ flex: 1 }}><Text style={s.sessionDay}>{(session.days || []).join(', ')}</Text><Text style={s.sessionMeta}>{session.start} – {session.end} · {session.location}</Text></View>
            <TouchableOpacity accessibilityLabel="Edit class" onPress={() => navigation.navigate('AddClass', { item: session })} style={s.deleteButton}><Icon name="create-outline" size={18} color={C.wine}/></TouchableOpacity>
            <TouchableOpacity accessibilityLabel="Delete class" onPress={() => confirmRemove(session)} style={s.deleteButton}><Icon name="trash-outline" size={18} color="#B42336"/></TouchableOpacity>
          </View>)}
          <TouchableOpacity style={s.textAction} onPress={() => navigation.navigate('Schedule')}><Text style={s.textActionLabel}>View in schedule</Text><Icon name="arrow-forward" size={16} color={C.wine}/></TouchableOpacity>
        </View> : null}
      </View>) : <View style={s.emptyCard}><Icon name="book-outline" size={34} color={C.wine}/><Text style={s.emptyCardTitle}>{search ? 'No courses found' : 'No courses yet'}</Text><Text style={s.emptyCardText}>{search ? 'Try another course name or code.' : 'Add a class to build your course list and schedule.'}</Text>{!search ? <PrimaryButton title="Add your first class" onPress={() => navigation.navigate('AddClass')} style={{ marginTop: 15, width: 190 }}/> : null}</View>}
    </ScrollView>
  </SafeAreaView>;
}
function ProfileTab({ navigation }) {
  const { profile, setProfile, logOut } = useAppData();
  const [form, setForm] = useState(profile);
  const update = (key, value) => setForm(old => ({ ...old, [key]: value }));
  const save = () => { setProfile(form); Alert.alert('Profile updated', 'Your profile details have been saved on this device.'); };
  const logout = () => Alert.alert('Log out', 'Are you sure you want to log out?', [{ text: 'Cancel', style: 'cancel' }, { text: 'Log out', style: 'destructive', onPress: logOut }]);
  return <SafeAreaView style={s.screen}>
    <StatusBar style="dark"/><Header title="My Profile" navigation={navigation}/>
    <ScrollView contentContainerStyle={s.sectionScroll} keyboardShouldPersistTaps="handled">
      <View style={s.profileHero}><View style={s.profileAvatar}><Icon name="person" size={43} color={C.wine}/></View><Text style={s.profileName}>{form.name || 'Your name'}</Text><Text style={s.profileRole}>Student · ClassSync</Text></View>
      <SectionHeading title="Personal information" subtitle="Keep your student details up to date"/>
      <Field label="Full name" placeholder="Enter your full name" value={form.name} onChangeText={v => update('name', v)} icon="person-outline"/>
      <Field label="University email" placeholder="name@university.edu" value={form.email} onChangeText={v => update('email', v)} icon="mail-outline" keyboardType="email-address"/>
      <Field label="University" placeholder="Your university" value={form.university} onChangeText={v => update('university', v)} icon="school-outline"/>
      <Field label="Student ID" placeholder="Enter your student ID" value={form.studentId} onChangeText={v => update('studentId', v)} icon="card-outline"/>
      <Field label="Program / Major" placeholder="e.g. Software Engineering" value={form.program} onChangeText={v => update('program', v)} icon="book-outline"/>
      <PrimaryButton title="Save changes" onPress={save} style={{ marginTop: 4 }}/>
      <TouchableOpacity style={s.logoutButton} onPress={logout}><Icon name="log-out-outline" size={19} color="#B42336"/><Text style={s.logoutText}>Log out</Text></TouchableOpacity>
      <Text style={s.profileFootnote}>Profile changes are kept while the app session is active in this prototype.</Text>
    </ScrollView>
  </SafeAreaView>;
}
function RemindersScreen({ navigation }) {
  const { reminders, setReminders, classes } = useAppData();
  const [title, setTitle] = useState('');
  const [note, setNote] = useState('');
  const [time, setTime] = useState('30 minutes before');
  const addReminder = () => {
    if (!title.trim()) return Alert.alert('Reminder title required', 'Enter what you want to be reminded about.');
    setReminders(old => [{ id: String(Date.now()), title: title.trim(), note: note.trim(), time, enabled: true }, ...old]);
    setTitle(''); setNote('');
    Alert.alert('Reminder added', 'Your reminder has been added to the list.');
  };
  const toggleReminder = id => setReminders(old => old.map(r => r.id === id ? { ...r, enabled: !r.enabled } : r));
  const removeReminder = id => Alert.alert('Delete reminder', 'Remove this reminder?', [{ text: 'Cancel', style: 'cancel' }, { text: 'Delete', style: 'destructive', onPress: () => setReminders(old => old.filter(r => r.id !== id)) }]);
  return <SafeAreaView style={s.screen}>
    <StatusBar style="dark"/><Header title="Reminders" navigation={navigation}/>
    <ScrollView contentContainerStyle={s.sectionScroll} keyboardShouldPersistTaps="handled">
      <SectionHeading title="Stay on track" subtitle="Keep track of classes, assignments and study time"/>
      <View style={s.reminderForm}>
        <Text style={s.formTitle}>Create a reminder</Text>
        <Field label="Reminder" placeholder="e.g. Prepare for database lecture" value={title} onChangeText={setTitle} icon="notifications-outline"/>
        <Field label="Note (optional)" placeholder="Add a little more detail" value={note} onChangeText={setNote} icon="create-outline"/>
        <Text style={s.fieldLabel}>Remind me</Text>
        <View style={s.reminderChoices}>{['At the time', '10 minutes before', '30 minutes before', '1 hour before'].map(option => <TouchableOpacity key={option} onPress={() => setTime(option)} style={[s.reminderChip, time === option && s.reminderChipActive]}><Text style={[s.reminderChipText, time === option && { color: C.white }]}>{option}</Text></TouchableOpacity>)}</View>
        <PrimaryButton title="Add reminder" onPress={addReminder} style={{ marginTop: 15 }}/>
      </View>
      <SectionHeading title="Your reminders" subtitle={`${reminders.filter(r => r.enabled).length} active`} />
      {reminders.length ? reminders.map(item => <View key={item.id} style={s.reminderCard}>
        <TouchableOpacity style={s.reminderToggle} onPress={() => toggleReminder(item.id)}><Icon name={item.enabled ? 'notifications' : 'notifications-off-outline'} size={21} color={item.enabled ? C.wine : C.muted}/></TouchableOpacity>
        <View style={{ flex: 1 }}><Text style={[s.reminderTitle, !item.enabled && s.disabledText]}>{item.title}</Text>{item.note ? <Text style={s.reminderNote}>{item.note}</Text> : null}<Text style={s.reminderTime}><Icon name="time-outline" size={13} color={C.muted}/> {item.time}</Text></View>
        <TouchableOpacity onPress={() => removeReminder(item.id)} style={s.deleteButton}><Icon name="trash-outline" size={18} color="#B42336"/></TouchableOpacity>
      </View>) : <View style={s.emptyCard}><Icon name="notifications-outline" size={34} color={C.wine}/><Text style={s.emptyCardTitle}>No reminders yet</Text><Text style={s.emptyCardText}>Add a reminder above to keep important tasks and classes on your radar.</Text></View>}
      {classes.length ? <Text style={s.reminderHint}>You currently have {classes.length} scheduled class session{classes.length === 1 ? '' : 's'}. These reminders are saved in the app; push notifications are not connected yet.</Text> : null}
    </ScrollView>
  </SafeAreaView>;
}
function MainTabs() {
  const tabIcon = { Home: 'home-outline', Schedule: 'calendar-outline', Courses: 'book-outline', Profile: 'person-outline' };
  return <Tab.Navigator screenOptions={({ route }) => ({
    headerShown: false, tabBarActiveTintColor: C.wine, tabBarInactiveTintColor: C.ink,
    tabBarStyle: s.tabBar, tabBarLabelStyle: s.tabLabel,
    tabBarIcon: ({ color, size }) => <Icon name={tabIcon[route.name]} color={color} size={size + 1}/>
  })}>
    <Tab.Screen name="Home" component={HomeScreen}/>
    <Tab.Screen name="Schedule" component={ScheduleScreen}/>
    <Tab.Screen name="Courses" component={CoursesTab}/>
    <Tab.Screen name="Profile" component={ProfileTab}/>
  </Tab.Navigator>;
}

export default function App() {
  const [loggedIn, setLoggedIn] = useState(false);
  const [classes, setClasses] = useState([]);
  const [profile, setProfile] = useState(emptyProfile);
  const [reminders, setReminders] = useState([]);

  // Shows the logged-in screens. "details" are profile fields the backend does not store.
  const enter = (user, userClasses, details = {}) => {
    setClasses(userClasses);
    setProfile({ ...emptyProfile, ...details, name: user.name, email: user.email });
    setLoggedIn(true);
  };
  // Clears everything, so the next person to log in does not see it.
  const leave = () => {
    setLoggedIn(false);
    setClasses([]);
    setProfile(emptyProfile);
    setReminders([]);
  };
  useEffect(() => api.onSessionExpired(() => {
    leave();
    Alert.alert('Logged out', 'Please log in again.');
  }), []);

  const value = useMemo(() => ({
    logIn: async (email, password) => {
      const user = await api.logIn(email, password);
      enter(user, await api.getClasses());
    },
    signUp: async form => enter(await api.signUp(form.name.trim(), form.email.trim(), form.password), [], { university: form.university.trim(), studentId: form.id.trim() }),
    logOut: async () => { await api.logOut(); leave(); },
    classes,
    saveClass: async item => {
      const saved = await api.saveClass(item);
      setClasses(old => [...old.filter(c => c.id !== saved.id), saved]);
    },
    deleteClass: async id => {
      await api.deleteClass(id);
      setClasses(old => old.filter(c => c.id !== id));
    },
    profile, setProfile, reminders, setReminders,
  }), [classes, profile, reminders]);
  return <AppData.Provider value={value}>
    <NavigationContainer>
      <Stack.Navigator screenOptions={{ headerShown: false }}>
        {!loggedIn ? <>
          <Stack.Screen name="Login" component={LoginScreen}/>
          <Stack.Screen name="SignUp" component={SignUpScreen}/>
        </> : <>
          <Stack.Screen name="Main" component={MainTabs}/>
          <Stack.Screen name="AddClass" component={AddClassScreen}/>
          <Stack.Screen name="Reminders" component={RemindersScreen}/>
        </>}
      </Stack.Navigator>
    </NavigationContainer>
  </AppData.Provider>;
}

const s = StyleSheet.create({
  authSafe: { flex: 1, backgroundColor: C.white, overflow: 'hidden' },
  authScroll: { flexGrow: 1, justifyContent: 'center', paddingHorizontal: 32, paddingVertical: 26 },
  authContent: { alignItems: 'center', paddingTop: 58, paddingBottom: 24 },
  blobTop: { position: 'absolute', width: 210, height: 135, backgroundColor: C.wine, top: -72, right: -28, borderBottomLeftRadius: 85, borderBottomRightRadius: 55, transform: [{ rotate: '-13deg' }] },
  blobBottom: { position: 'absolute', width: 190, height: 125, backgroundColor: C.wine, bottom: -82, left: -70, borderTopRightRadius: 90, borderTopLeftRadius: 40, transform: [{ rotate: '18deg' }] },
  logo: { width: 97, height: 97, borderRadius: 17, backgroundColor: C.wine, alignItems: 'center', justifyContent: 'center', marginBottom: 13, shadowColor: C.wineDark, shadowOpacity: 0.15, shadowRadius: 8, elevation: 4 },
  brand: { fontSize: 27, fontWeight: '800', color: C.ink, letterSpacing: -0.5 },
  tagline: { fontSize: 10, color: '#4D5152', marginTop: 13, marginBottom: 28 },
  authFields: { width: '100%', gap: 12 },
  fieldWrap: { width: '100%', marginBottom: 12 },
  fieldLabel: { fontSize: 14, fontWeight: '600', color: C.ink, marginBottom: 6 },
  inputBox: { minHeight: 44, borderWidth: 1, borderColor: '#CFCFCF', borderRadius: 6, paddingHorizontal: 10, flexDirection: 'row', alignItems: 'center', backgroundColor: C.white },
  input: { flex: 1, fontSize: 12, color: C.ink, paddingVertical: 10, paddingHorizontal: 7 },
  primaryBtn: { backgroundColor: C.wine, borderRadius: 6, height: 43, alignItems: 'center', justifyContent: 'center', width: '100%' },
  primaryBtnText: { color: C.white, fontSize: 13, fontWeight: '600' },
  orRow: { flexDirection: 'row', alignItems: 'center', width: '100%', marginVertical: 19, gap: 12 },
  orLine: { flex: 1, height: 1, backgroundColor: '#D4D4D4' },
  orText: { color: '#444', fontSize: 11 },
  outlineBtn: { height: 43, width: '100%', borderWidth: 1, borderColor: '#CFCFCF', borderRadius: 6, flexDirection: 'row', alignItems: 'center', justifyContent: 'center', gap: 8, backgroundColor: C.white },
  outlineBtnText: { fontSize: 11, fontWeight: '600', color: C.ink },
  authFooter: { fontSize: 11, color: C.muted, marginTop: 23 },
  link: { color: C.wine, fontWeight: '700' },
  screen: { flex: 1, backgroundColor: C.bg },
  homeScroll: { paddingHorizontal: 16, paddingTop: 22, paddingBottom: 30 },
  homeTop: { flexDirection: 'row', alignItems: 'center', justifyContent: 'space-between', marginBottom: 42 },
  greeting: { fontSize: 21, fontWeight: '800', color: C.ink },
  semester: { fontSize: 13, color: '#555', marginTop: 4 },
  avatar: { width: 58, height: 58, borderRadius: 30, backgroundColor: C.white, alignItems: 'center', justifyContent: 'center' },
  nextCard: { backgroundColor: C.wine, borderRadius: 13, padding: 19, minHeight: 145, marginBottom: 30, shadowColor: C.wineDark, shadowOpacity: 0.12, shadowRadius: 7, elevation: 3 },
  nextLabel: { flexDirection: 'row', alignItems: 'center', gap: 7, marginBottom: 12 },
  nextLabelText: { color: C.white, fontSize: 11 },
  nextName: { color: C.white, fontWeight: '700', fontSize: 13, marginBottom: 11 },
  nextInfo: { flexDirection: 'row', alignItems: 'center', gap: 8, marginTop: 7 },
  nextInfoText: { color: C.white, fontSize: 11 },
  nextArrow: { position: 'absolute', right: 19, bottom: 17 },
  quickGrid: { flexDirection: 'row', flexWrap: 'wrap', justifyContent: 'space-between', gap: 14 },
  quickTile: { width: '47%', minHeight: 112, borderRadius: 13, borderWidth: 1, borderColor: '#E0DCDD', backgroundColor: C.bg, alignItems: 'center', justifyContent: 'center', gap: 8 },
  quickLabel: { color: C.ink, fontSize: 13, fontWeight: '600' },
  pageHeader: { height: 62, flexDirection: 'row', alignItems: 'center', justifyContent: 'space-between', paddingHorizontal: 14 },
  backButton: { width: 34, alignItems: 'flex-start' },
  pageTitle: { fontSize: 19, fontWeight: '800', color: C.ink },
  segment: { flexDirection: 'row', height: 28, marginHorizontal: '14%', backgroundColor: C.ink, borderRadius: 5, overflow: 'hidden', marginTop: 4 },
  segmentSide: { flex: 1, alignItems: 'center', justifyContent: 'center' },
  segmentActive: { backgroundColor: C.wine, borderRadius: 5 },
  segmentText: { color: C.white, fontSize: 12, fontWeight: '600' },
  segmentTextActive: { color: C.white },
  daysRow: { flexDirection: 'row', justifyContent: 'space-around', paddingVertical: 18, marginHorizontal: 16, borderBottomWidth: 1, borderColor: '#E0E0E0' },
  dayCell: { alignItems: 'center', gap: 5 },
  dayName: { fontSize: 12, color: C.ink, fontWeight: '600' },
  selectedDayText: { color: C.wine },
  dateBubble: { minWidth: 29, height: 28, borderRadius: 5, alignItems: 'center', justifyContent: 'center' },
  dateSelected: { backgroundColor: C.wine },
  dateText: { color: C.ink, fontSize: 12 },
  dateSelectedText: { color: C.white },
  timeline: { flex: 1, paddingHorizontal: 13, paddingTop: 7 },
  timeRow: { minHeight: 54, flexDirection: 'row', alignItems: 'flex-start' },
  timeLabel: { width: 38, fontSize: 10, color: C.ink, paddingTop: 8 },
  timeTrack: { flex: 1, minHeight: 54, borderTopWidth: 1, borderColor: '#D8D8D8', paddingTop: 2 },
  eventCard: { minHeight: 68, borderLeftWidth: 5, borderLeftColor: C.wine, borderRadius: 5, padding: 8, marginBottom: 5 },
  eventTitle: { fontSize: 11, color: C.ink, fontWeight: '700', marginBottom: 5 },
  eventSub: { fontSize: 10, color: C.ink, marginTop: 3 },
  listView: { flex: 1, padding: 16 },
  listClass: { backgroundColor: C.pink, borderLeftWidth: 5, borderRadius: 7, padding: 13, marginBottom: 12 },
  emptyText: { color: C.muted, fontSize: 13, textAlign: 'center', marginTop: 25 },
  addScroll: { paddingHorizontal: 18, paddingTop: 30 },
  twoCols: { flexDirection: 'row', gap: 12, alignItems: 'flex-start' },
  pickerBox: { minHeight: 44, borderWidth: 1, borderColor: '#CFCFCF', borderRadius: 6, paddingHorizontal: 9, flexDirection: 'row', alignItems: 'center', justifyContent: 'space-between', marginBottom: 9, backgroundColor: C.white },
  pickerValue: { fontSize: 11, color: '#666', flexShrink: 1 },
  dayChoices: { flexDirection: 'row', flexWrap: 'wrap', gap: 7, marginBottom: 16 },
  dayChip: { borderWidth: 1, borderColor: '#D0D0D0', borderRadius: 6, paddingHorizontal: 11, paddingVertical: 7 },
  dayChipActive: { backgroundColor: C.wine, borderColor: C.wine },
  dayChipText: { fontSize: 11, color: C.ink },
  selectWrap: { height: 44, borderWidth: 1, borderColor: '#CFCFCF', borderRadius: 6, paddingHorizontal: 9, justifyContent: 'center', marginBottom: 13, backgroundColor: C.white, overflow: 'hidden' },
  timeOptions: { borderWidth: 1, borderColor: '#D5D5D5', borderRadius: 6, backgroundColor: C.white, maxHeight: 150, marginTop: -7, marginBottom: 12, overflow: 'hidden' },
  timeOption: { paddingHorizontal: 10, paddingVertical: 8, fontSize: 11, color: C.ink, borderBottomWidth: 1, borderBottomColor: '#EEEEEE' },
  colorsRow: { flexDirection: 'row', alignItems: 'center', justifyContent: 'space-around', marginTop: 4 },
  colorOuter: { width: 44, height: 44, borderRadius: 13, alignItems: 'center', justifyContent: 'center' },
  colorOuterSelected: { backgroundColor: '#F4E7D4' },
  colorDot: { width: 34, height: 34, borderRadius: 20 },
  tabBar: { height: Platform.OS === 'ios' ? 66 : 62, paddingTop: 6, paddingBottom: Platform.OS === 'ios' ? 8 : 5, backgroundColor: C.bg, borderTopColor: '#E0E0E0' },
  tabLabel: { fontSize: 10, fontWeight: '500' },
  simpleContent: { flex: 1, alignItems: 'center', justifyContent: 'center', padding: 30 },
  simpleTitle: { fontSize: 21, fontWeight: '800', color: C.ink, marginTop: 14 },
  sectionScroll: { paddingHorizontal: 17, paddingTop: 13, paddingBottom: 34 },
  sectionHeading: { flexDirection: 'row', alignItems: 'center', marginBottom: 17, gap: 12 },
  sectionTitle: { fontSize: 19, fontWeight: '800', color: C.ink },
  sectionSubtitle: { fontSize: 11, color: C.muted, marginTop: 4, lineHeight: 16 },
  smallIconButton: { width: 38, height: 38, borderRadius: 10, backgroundColor: C.wine, alignItems: 'center', justifyContent: 'center' },
  searchBox: { height: 44, borderWidth: 1, borderColor: C.line, borderRadius: 8, backgroundColor: C.white, flexDirection: 'row', alignItems: 'center', paddingHorizontal: 12, gap: 8, marginBottom: 16 },
  searchInput: { flex: 1, fontSize: 12, color: C.ink, paddingVertical: 8 },
  courseCard: { backgroundColor: C.white, borderRadius: 10, borderWidth: 1, borderColor: '#E8E3E5', marginBottom: 12, overflow: 'hidden' },
  courseCardTop: { minHeight: 76, padding: 12, flexDirection: 'row', alignItems: 'center', gap: 10 },
  courseColor: { width: 43, height: 43, borderRadius: 10, alignItems: 'center', justifyContent: 'center' },
  courseName: { color: C.ink, fontSize: 12, fontWeight: '700', lineHeight: 17 },
  courseCode: { color: C.muted, fontSize: 10, marginTop: 4 },
  courseCount: { backgroundColor: '#F7EDF1', borderRadius: 20, paddingHorizontal: 8, paddingVertical: 5 },
  courseCountText: { color: C.wine, fontSize: 9, fontWeight: '600' },
  courseDetails: { borderTopWidth: 1, borderTopColor: '#EEE8EA', padding: 13, backgroundColor: '#FFFCFD' },
  detailHeading: { color: C.muted, fontSize: 9, fontWeight: '800', letterSpacing: 0.7, marginBottom: 9 },
  courseSession: { flexDirection: 'row', alignItems: 'flex-start', gap: 9, paddingVertical: 7 },
  sessionDay: { color: C.ink, fontSize: 11, fontWeight: '700' },
  sessionMeta: { color: C.muted, fontSize: 10, marginTop: 3, lineHeight: 15 },
  textAction: { flexDirection: 'row', alignItems: 'center', gap: 5, alignSelf: 'flex-start', marginTop: 8 },
  textActionLabel: { color: C.wine, fontSize: 11, fontWeight: '700' },
  emptyCard: { backgroundColor: C.white, borderRadius: 12, borderWidth: 1, borderColor: '#E8E3E5', alignItems: 'center', padding: 24, marginTop: 5 },
  emptyCardTitle: { color: C.ink, fontSize: 14, fontWeight: '800', marginTop: 11 },
  emptyCardText: { color: C.muted, fontSize: 11, textAlign: 'center', lineHeight: 17, marginTop: 6, maxWidth: 260 },
  profileHero: { alignItems: 'center', paddingVertical: 18, marginBottom: 20, backgroundColor: C.white, borderRadius: 12, borderWidth: 1, borderColor: '#E8E3E5' },
  profileAvatar: { width: 76, height: 76, borderRadius: 40, backgroundColor: C.pink, alignItems: 'center', justifyContent: 'center', marginBottom: 10 },
  profileName: { color: C.ink, fontSize: 18, fontWeight: '800' },
  profileRole: { color: C.muted, fontSize: 11, marginTop: 4 },
  logoutButton: { height: 46, borderWidth: 1, borderColor: '#F0C9CE', borderRadius: 8, flexDirection: 'row', alignItems: 'center', justifyContent: 'center', gap: 8, marginTop: 15, backgroundColor: C.white },
  logoutText: { color: '#B42336', fontSize: 12, fontWeight: '700' },
  profileFootnote: { color: C.muted, fontSize: 9, textAlign: 'center', marginTop: 12 },
  reminderForm: { backgroundColor: C.white, borderRadius: 11, borderWidth: 1, borderColor: '#E8E3E5', padding: 14, marginBottom: 24 },
  formTitle: { color: C.ink, fontSize: 14, fontWeight: '800', marginBottom: 15 },
  reminderChoices: { flexDirection: 'row', flexWrap: 'wrap', gap: 7, marginTop: 2 },
  reminderChip: { borderWidth: 1, borderColor: '#D9D1D4', borderRadius: 18, paddingHorizontal: 10, paddingVertical: 7 },
  reminderChipActive: { backgroundColor: C.wine, borderColor: C.wine },
  reminderChipText: { color: C.ink, fontSize: 10 },
  reminderCard: { backgroundColor: C.white, borderWidth: 1, borderColor: '#E8E3E5', borderRadius: 10, padding: 12, marginBottom: 10, flexDirection: 'row', alignItems: 'center', gap: 10 },
  reminderToggle: { width: 35, height: 35, borderRadius: 9, backgroundColor: '#F8EDF1', alignItems: 'center', justifyContent: 'center' },
  reminderTitle: { color: C.ink, fontSize: 12, fontWeight: '700' },
  reminderNote: { color: C.muted, fontSize: 10, marginTop: 4 },
  reminderTime: { color: C.muted, fontSize: 10, marginTop: 6 },
  deleteButton: { width: 30, height: 34, alignItems: 'center', justifyContent: 'center' },
  disabledText: { color: C.muted, textDecorationLine: 'line-through' },
  reminderHint: { color: C.muted, fontSize: 10, lineHeight: 15, textAlign: 'center', marginTop: 8, marginBottom: 12 },
});
