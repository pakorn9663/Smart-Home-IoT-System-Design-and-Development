import '@mantine/core/styles.css';
import '@mantine/charts/styles.css';
import '@mantine/notifications/styles.css';
import './index.css';
import { createRoot } from 'react-dom/client';
import { MantineProvider, createTheme } from '@mantine/core';
import { Notifications } from '@mantine/notifications';
import { App } from './App';

const theme = createTheme({ primaryColor: 'teal', defaultRadius: 'md', fontFamily: 'Inter, Segoe UI, sans-serif' });
createRoot(document.getElementById('root')!).render(
  <MantineProvider theme={theme} defaultColorScheme="dark"><Notifications position="top-right" /><App /></MantineProvider>,
);
