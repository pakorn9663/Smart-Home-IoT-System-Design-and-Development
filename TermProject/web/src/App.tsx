import { useEffect, useMemo, useRef, useState } from 'react';
import { Alert, AppShell, Badge, Button, Card, Container, Group, Loader, Paper, Select, SimpleGrid, Stack, Table, Text, ThemeIcon, Title } from '@mantine/core';
import { LineChart } from '@mantine/charts';
import { useInterval } from '@mantine/hooks';
import { notifications } from '@mantine/notifications';

type Latest = { device_id: string; online: boolean; stale: boolean; last_seen: string | null; received_at: string | null; readings: Record<string, number | null>; states: Record<string, boolean | string | null>; quality: Record<string, string>; laser: boolean | null };
type EventItem = { event_id: string; type: string; active: boolean; value: number | null; received_at: string };
type HistoryPoint = { received_at: string; readings: Record<string, number | null> };
const emptyLatest: Latest = { device_id: 'esp32-01', online: false, stale: true, last_seen: null, received_at: null, readings: {}, states: {}, quality: {}, laser: null };
const metrics = [{ value: 'temperature_c', label: 'Temperature (°C)' }, { value: 'humidity_pct', label: 'Humidity (%RH)' }, { value: 'mq2_raw', label: 'Gas / smoke (raw)' }, { value: 'water_raw', label: 'Water (raw)' }, { value: 'ldr_raw', label: 'Light (raw)' }];
const valueText = (value: number | null | undefined, suffix = '') => value == null ? '—' : `${Number.isInteger(value) ? value : value.toFixed(1)}${suffix}`;

function SensorCard({ title, value, status, color = 'teal' }: { title: string; value: string; status: string; color?: string }) {
  return <Card withBorder shadow="sm" padding="lg"><Group justify="space-between" align="flex-start"><Stack gap={4}><Text c="dimmed" size="sm" fw={600}>{title}</Text><Text fz={28} fw={700}>{value}</Text></Stack><Badge color={color} variant="light">{status}</Badge></Group></Card>;
}

export function App() {
  const [latest, setLatest] = useState<Latest>(emptyLatest);
  const [events, setEvents] = useState<EventItem[]>([]);
  const [history, setHistory] = useState<HistoryPoint[]>([]);
  const [metric, setMetric] = useState('temperature_c');
  const [loading, setLoading] = useState(true);
  const [error, setError] = useState<string | null>(null);
  const [pending, setPending] = useState(false);
  const [beamSoundSilenced, setBeamSoundSilenced] = useState(false);
  const [beamSoundBlocked, setBeamSoundBlocked] = useState(false);
  const alertAudio = useRef<HTMLAudioElement | null>(null);

  async function refresh() {
    try {
      const responses = await Promise.all([fetch('/api/sensors/latest?device_id=esp32-01'), fetch('/api/events?device_id=esp32-01&limit=12'), fetch(`/api/sensors/history?device_id=esp32-01&metric=${metric}&limit=60`)]);
      if (responses.some((response) => !response.ok)) throw new Error('API unavailable');
      setLatest(await responses[0].json()); setEvents((await responses[1].json()).items ?? []); setHistory((await responses[2].json()).items ?? []); setError(null);
    } catch (cause) { setError(cause instanceof Error ? cause.message : 'Unable to load dashboard'); } finally { setLoading(false); }
  }

  useEffect(() => { void refresh(); }, [metric]);
  const interval = useInterval(() => void refresh(), 500);
  useEffect(() => { interval.start(); return interval.stop; }, []);
  const chartData = useMemo(() => history.map((point) => ({ time: new Date(point.received_at).toLocaleTimeString('th-TH'), value: point.readings?.[metric] ?? null })), [history, metric]);

  async function setLaser(command: 'ON' | 'OFF') {
    setPending(true);
    try {
      const response = await fetch('/api/devices/esp32-01/command', { method: 'POST', headers: { 'Content-Type': 'application/json' }, body: JSON.stringify({ command }) });
      if (!response.ok) throw new Error((await response.json()).detail ?? 'Command failed');
      const created = await response.json();
      for (let attempt = 0; attempt < 10; attempt += 1) {
        await new Promise((resolve) => setTimeout(resolve, 500));
        const status = await fetch(`/api/commands/${created.command_id}`).then((result) => result.json());
        if (status.status === 'applied') {
          notifications.show({
            title: `Laser ${command}`,
            message: `ESP32 acknowledged Laser ${command}`,
            color: command === 'ON' ? 'teal' : 'gray',
          });
          await refresh();
          return;
        }
        if (['failed', 'timeout'].includes(status.status)) throw new Error(status.error ?? status.status);
      }
      throw new Error('No acknowledgement from ESP32');
    } catch (cause) { notifications.show({ title: 'Laser command failed', message: cause instanceof Error ? cause.message : 'Unknown error', color: 'red' }); } finally { setPending(false); }
  }

  const isOnline = Boolean(latest.online && !latest.stale);
  const state = (name: string) => isOnline ? latest.states?.[name] : false;
  const label = (name: string, active: string, inactive: string) => !isOnline ? 'OFFLINE' : (state(name) == null ? 'UNKNOWN' : state(name) ? active : inactive);
  const beamBroken = isOnline && Boolean(state('laser_beam_broken'));

  useEffect(() => {
    const audio = alertAudio.current ?? new Audio('/alert.mp3');
    alertAudio.current = audio;
    audio.loop = true;
    audio.preload = 'auto';
    if (beamBroken && !beamSoundSilenced) {
      void audio.play().then(() => setBeamSoundBlocked(false)).catch(() => setBeamSoundBlocked(true));
    } else {
      audio.pause();
      audio.currentTime = 0;
      if (!beamBroken) {
        setBeamSoundSilenced(false);
        setBeamSoundBlocked(false);
      }
    }
  }, [beamBroken, beamSoundSilenced]);

  useEffect(() => () => alertAudio.current?.pause(), []);

  function stopBeamSound() {
    setBeamSoundSilenced(true);
    alertAudio.current?.pause();
    if (alertAudio.current) alertAudio.current.currentTime = 0;
  }

  function playBeamSound() {
    setBeamSoundSilenced(false);
    if (alertAudio.current) {
      void alertAudio.current.play().then(() => setBeamSoundBlocked(false)).catch(() => setBeamSoundBlocked(true));
    }
  }

  const alerts = [
    { active: Boolean(state('gas_warning')), title: 'Gas / smoke alert', message: 'Gas or smoke level is above the warning threshold.' },
    { active: Boolean(state('flame_detected')), title: 'Flame alert', message: 'Flame detected. Check the area immediately.' },
    { active: Boolean(state('water_detected')), title: 'Water alert', message: 'Water detected. Check for leaks.' },
    { active: beamBroken, title: 'Laser beam alert', message: 'Laser beam interrupted. Check the protected area.' },
  ].filter((alert) => alert.active);
  const alarm = alerts.length > 0;
  return <AppShell header={{ height: 72 }} padding="md"><AppShell.Header><Container size="xl" h="100%"><Group h="100%" justify="space-between"><Group><ThemeIcon size="lg" radius="xl" color={alarm ? 'red' : 'teal'}>⌂</ThemeIcon><Stack gap={0}><Title order={3}>Smart Home Safety</Title><Text size="xs" c="dimmed">ESP32 monitoring & control</Text></Stack></Group><Group><Badge color={latest.online && !latest.stale ? 'teal' : 'red'} size="lg" variant="dot">{latest.online && !latest.stale ? 'ESP32 online' : 'ESP32 offline'}</Badge><Text size="sm" c="dimmed">{latest.received_at ? new Date(latest.received_at).toLocaleString('th-TH') : 'No data'}</Text></Group></Group></Container></AppShell.Header><AppShell.Main><Container size="xl"><Stack gap="lg">
    {loading && <Paper withBorder p="lg"><Group><Loader size="sm" /><Text>Loading sensor data…</Text></Group></Paper>}{error && <Alert color="red" title="Dashboard cannot reach the API">{error}</Alert>}{!isOnline && !loading && <Alert color="gray" title="ESP32 offline">ESP32 is currently offline. Sensor data is cached and active safety alerts are paused.</Alert>}{alerts.map((alert) => <Alert key={alert.title} color="red" title={alert.title}><Group justify="space-between"><Text>{alert.message}</Text>{alert.title === 'Laser beam alert' && (beamSoundSilenced || beamSoundBlocked ? <Button color="red" variant="light" onClick={playBeamSound}>Play alert sound</Button> : <Button color="gray" variant="light" onClick={stopBeamSound}>Turn off alert sound</Button>)}</Group></Alert>)}
    <SimpleGrid cols={{ base: 1, sm: 2, lg: 3 }}>
      <SensorCard title="Temperature" value={valueText(latest.readings.temperature_c, ' °C')} status={!isOnline ? 'OFFLINE' : (latest.quality.dht ?? 'UNKNOWN')} color={!isOnline ? 'gray' : (latest.quality.dht === 'VALID' ? 'teal' : 'red')} />
      <SensorCard title="Humidity" value={valueText(latest.readings.humidity_pct, ' %')} status={!isOnline ? 'OFFLINE' : (latest.quality.dht ?? 'UNKNOWN')} color={!isOnline ? 'gray' : (latest.quality.dht === 'VALID' ? 'cyan' : 'red')} />
      <SensorCard title="Light" value={valueText(latest.readings.ldr_raw)} status={!isOnline ? 'OFFLINE' : label('dark', 'DARK', 'BRIGHT')} color={!isOnline ? 'gray' : (state('dark') ? 'gray' : 'yellow')} />
      <SensorCard title="Gas / smoke" value={valueText(latest.readings.mq2_raw)} status={!isOnline ? 'OFFLINE' : (state('gas_warning') ? 'WARNING' : (latest.quality.mq2 ?? 'UNKNOWN'))} color={!isOnline ? 'gray' : (state('gas_warning') ? 'red' : (latest.quality.mq2 === 'WARMING_UP' ? 'yellow' : 'green'))} />
      <SensorCard title="Flame" value={!isOnline ? '—' : label('flame_detected', 'DETECTED', 'Not detected')} status={!isOnline ? 'OFFLINE' : (state('flame_detected') ? 'DETECTED' : (latest.quality.flame ?? 'UNKNOWN'))} color={!isOnline ? 'gray' : (state('flame_detected') ? 'red' : 'green')} />
      <SensorCard title="Water" value={valueText(latest.readings.water_raw)} status={!isOnline ? 'OFFLINE' : (latest.quality.water === 'UNKNOWN' ? 'UNKNOWN' : label('water_detected', 'WET', 'DRY'))} color={!isOnline ? 'gray' : (latest.quality.water === 'UNKNOWN' ? 'yellow' : state('water_detected') ? 'blue' : 'green')} />
      <SensorCard title="Laser Beam" value={!isOnline ? 'OFF' : (latest.laser == null ? '—' : latest.laser ? 'ON' : 'OFF')} status={!isOnline ? 'OFFLINE' : (!latest.laser ? 'OFF' : (beamBroken ? 'BEAM BROKEN' : 'BEAM OK'))} color={!isOnline || !latest.laser ? 'gray' : (beamBroken ? 'red' : 'green')} />
    </SimpleGrid>
    <Card withBorder shadow="sm" padding="lg"><Group justify="space-between"><Stack gap={2}><Title order={4}>Laser control</Title><Text size="sm" c="dimmed">Complete after ESP32 acknowledgement.</Text></Stack><Group><Button color="red" loading={pending} disabled={!latest.online || latest.stale} onClick={() => void setLaser('ON')}>Laser ON</Button><Button variant="light" loading={pending} disabled={!latest.online || latest.stale} onClick={() => void setLaser('OFF')}>Laser OFF</Button></Group></Group></Card>
    <Card withBorder shadow="sm" padding="lg"><Group justify="space-between" mb="md"><Title order={4}>Sensor history</Title><Select data={metrics} value={metric} onChange={(value) => value && setMetric(value)} w={230} /></Group>{chartData.length ? <LineChart h={280} data={chartData} dataKey="time" series={[{ name: 'value', color: 'teal.5' }]} curveType="linear" connectNulls={false} /> : <Text c="dimmed">No historical data yet.</Text>}</Card>
    <Card withBorder shadow="sm" padding="lg"><Title order={4} mb="md">Recent events</Title><Table.ScrollContainer minWidth={620}><Table striped highlightOnHover><Table.Thead><Table.Tr><Table.Th>Time</Table.Th><Table.Th>Event</Table.Th><Table.Th>State</Table.Th><Table.Th>Value</Table.Th></Table.Tr></Table.Thead><Table.Tbody>{events.map((event) => <Table.Tr key={event.event_id}><Table.Td>{new Date(event.received_at).toLocaleString('th-TH')}</Table.Td><Table.Td>{event.type}</Table.Td><Table.Td><Badge color={event.active ? 'red' : 'green'}>{event.active ? 'ENTERED' : 'CLEARED'}</Badge></Table.Td><Table.Td>{valueText(event.value)}</Table.Td></Table.Tr>)}</Table.Tbody></Table></Table.ScrollContainer>{!events.length && <Text c="dimmed" mt="md">No events recorded.</Text>}</Card>
  </Stack></Container></AppShell.Main></AppShell>;
}
