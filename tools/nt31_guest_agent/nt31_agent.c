/*
 * Generated using Google AI Studio (2026-12-12).
 * Cui - Windows NT 3.1 QEMU Guest Test Agent (Winsock 1.1 TCP Daemon).
 *
 * Runs inside the golden Windows NT 3.1 VM (started at user login prior to
 * saving the QEMU `ready` snapshot). Listens on TCP port 9000, receives a
 * compiled test PE executable from the host, runs it on the live desktop,
 * captures stdout/stderr and exit code, and returns the result over TCP.
 *
 * Strictly uses stock Windows NT 3.1 RTM/SP3 exports (kernel32 + wsock32 +
 * crtdll).
 */

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <winsock.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define AGENT_PORT 9000
#define AGENT_MAGIC 0x54495543u /* 'CUIT' */
#define AGENT_MAX_BIN_BYTES (8u * 1024u * 1024u)
#define AGENT_MAX_OUT_BYTES (256u * 1024u)
#define AGENT_TIMEOUT_MS 60000u

static int
recv_all (SOCKET s, uint8_t *buf, size_t len)
{
  size_t got = 0;
  while (got < len)
    {
      int n = recv (s, (char *)(buf + got), (int)(len - got), 0);
      if (n <= 0)
        {
          return 0;
        }
      got += (size_t)n;
    }
  return 1;
}

static int
send_all (SOCKET s, const uint8_t *buf, size_t len)
{
  size_t sent = 0;
  while (sent < len)
    {
      int n = send (s, (const char *)(buf + sent), (int)(len - sent), 0);
      if (n <= 0)
        {
          return 0;
        }
      sent += (size_t)n;
    }
  return 1;
}

static uint32_t
load_le32 (const uint8_t b[4])
{
  return (uint32_t)b[0] | ((uint32_t)b[1] << 8) | ((uint32_t)b[2] << 16)
         | ((uint32_t)b[3] << 24);
}

static void
store_le32 (uint8_t b[4], uint32_t v)
{
  b[0] = (uint8_t)(v & 0xFFu);
  b[1] = (uint8_t)((v >> 8) & 0xFFu);
  b[2] = (uint8_t)((v >> 16) & 0xFFu);
  b[3] = (uint8_t)((v >> 24) & 0xFFu);
}

static int
run_binary_and_capture (const char *exe_path, uint32_t *out_exit_code,
                        uint8_t *out_buf, size_t out_cap, size_t *out_len)
{
  SECURITY_ATTRIBUTES sa;
  HANDLE pipe_read = NULL;
  HANDLE pipe_write = NULL;
  STARTUPINFOA si;
  PROCESS_INFORMATION pi;
  char cmd_buf[512];
  DWORD wait_res;
  DWORD exit_code = 1;
  size_t total = 0;

  memset (&sa, 0, sizeof (sa));
  sa.nLength = sizeof (sa);
  sa.bInheritHandle = TRUE;

  if (!CreatePipe (&pipe_read, &pipe_write, &sa, 0))
    {
      return 0;
    }

  memset (&si, 0, sizeof (si));
  si.cb = sizeof (si);
  si.dwFlags = STARTF_USESTDHANDLES;
  si.hStdOutput = pipe_write;
  si.hStdError = pipe_write;
  si.hStdInput = GetStdHandle (STD_INPUT_HANDLE);

  memset (&pi, 0, sizeof (pi));
  snprintf (cmd_buf, sizeof (cmd_buf), "\"%s\"", exe_path);

  if (!CreateProcessA (NULL, cmd_buf, NULL, NULL, TRUE, 0, NULL, NULL, &si,
                       &pi))
    {
      CloseHandle (pipe_read);
      CloseHandle (pipe_write);
      return 0;
    }

  /* Close write end in parent so ReadFile hits EOF when child exits */
  CloseHandle (pipe_write);

  for (;;)
    {
      DWORD avail = 0;
      char chunk[1024];
      DWORD got = 0;
      if (ReadFile (pipe_read, chunk, sizeof (chunk), &got, NULL) && got > 0)
        {
          size_t copy = (size_t)got;
          if (total + copy > out_cap)
            {
              copy = out_cap - total;
            }
          if (copy > 0)
            {
              memcpy (out_buf + total, chunk, copy);
              total += copy;
            }
        }
      else
        {
          break;
        }
      (void)avail;
    }

  wait_res = WaitForSingleObject (pi.hProcess, AGENT_TIMEOUT_MS);
  if (wait_res == WAIT_TIMEOUT)
    {
      TerminateProcess (pi.hProcess, 124u);
      exit_code = 124u;
    }
  else
    {
      GetExitCodeProcess (pi.hProcess, &exit_code);
    }

  CloseHandle (pi.hThread);
  CloseHandle (pi.hProcess);
  CloseHandle (pipe_read);

  *out_exit_code = (uint32_t)exit_code;
  *out_len = total;
  return 1;
}

static void
handle_client (SOCKET client)
{
  uint8_t hdr[8];
  uint32_t magic;
  uint32_t bin_len;
  uint8_t *bin_buf;
  uint8_t *out_buf;
  FILE *fp;
  const char *exe_path = "C:\\cui_run.exe";
  uint32_t exit_code = 255u;
  size_t out_len = 0;
  uint8_t resp_hdr[8];

  if (!recv_all (client, hdr, 8))
    {
      return;
    }
  magic = load_le32 (hdr + 0);
  bin_len = load_le32 (hdr + 4);
  if (magic != AGENT_MAGIC || bin_len == 0 || bin_len > AGENT_MAX_BIN_BYTES)
    {
      return;
    }

  bin_buf = (uint8_t *)malloc (bin_len);
  out_buf = (uint8_t *)malloc (AGENT_MAX_OUT_BYTES);
  if (!bin_buf || !out_buf)
    {
      free (bin_buf);
      free (out_buf);
      return;
    }

  if (recv_all (client, bin_buf, bin_len))
    {
      DeleteFileA (exe_path);
      fp = fopen (exe_path, "wb");
      if (fp)
        {
          fwrite (bin_buf, 1, bin_len, fp);
          fclose (fp);
          run_binary_and_capture (exe_path, &exit_code, out_buf,
                                  AGENT_MAX_OUT_BYTES, &out_len);
          DeleteFileA (exe_path);
        }
      store_le32 (resp_hdr + 0, exit_code);
      store_le32 (resp_hdr + 4, (uint32_t)out_len);
      send_all (client, resp_hdr, 8);
      if (out_len > 0)
        {
          send_all (client, out_buf, out_len);
        }
    }

  free (bin_buf);
  free (out_buf);
}

int
main (int argc, char **argv)
{
  WSADATA wsa;
  SOCKET server;
  struct sockaddr_in addr;
  (void)argc;
  (void)argv;

  if (WSAStartup (MAKEWORD (1, 1), &wsa) != 0)
    {
      printf ("WSAStartup failed\n");
      return 1;
    }

  server = socket (AF_INET, SOCK_STREAM, 0);
  if (server == INVALID_SOCKET)
    {
      printf ("socket() failed\n");
      WSACleanup ();
      return 1;
    }

  memset (&addr, 0, sizeof (addr));
  addr.sin_family = AF_INET;
  addr.sin_addr.s_addr = htonl (INADDR_ANY);
  addr.sin_port = htons (AGENT_PORT);

  if (bind (server, (struct sockaddr *)&addr, sizeof (addr)) != 0
      || listen (server, 4) != 0)
    {
      printf ("bind/listen failed\n");
      closesocket (server);
      WSACleanup ();
      return 1;
    }

  printf ("Cui NT 3.1 guest test agent listening on TCP port %d...\n",
          AGENT_PORT);
  fflush (stdout);

  for (;;)
    {
      SOCKET client = accept (server, NULL, NULL);
      if (client != INVALID_SOCKET)
        {
          handle_client (client);
          closesocket (client);
        }
    }

  closesocket (server);
  WSACleanup ();
  return 0;
}
