/*
 * Generated using Google AI Studio (2026-12-12).
 * Cui - Minimal Windows NT 3.1 CRT startup object (crt0).
 *
 * Linked when compiling for Windows NT 3.1 with Clang + MinGW-w64 using
 * `-nostdlib -lcrtdll -lkernel32 -luser32 -lgdi32`.
 *
 * Strictly imports only stock Windows NT 3.1 RTM/SP3 kernel32.dll exports
 * (GetCommandLineA, GetModuleHandleA, GetStartupInfoA, ExitProcess) and avoids
 * post-NT 3.1 APIs such as GetEnvironmentStringsA / FreeEnvironmentStringsA.
 *
 * Supports both console (`main`) and GUI (`WinMain`) applications without
 * imposing a single entry point on developers:
 * - Console targets compile without CUI_NT31_GUI_ENTRY and link with
 *   `-Wl,-e,_mainCRTStartup`
 * - GUI targets compile with CUI_NT31_GUI_ENTRY=1 and link with
 *   `-Wl,-e,_WinMainCRTStartup`
 * - Custom entry points may specify `-Wl,-e,_my_entry` directly.
 */

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <stddef.h>
#include <stdint.h>

#if !defined(CUI_NT31_GUI_ENTRY)

extern int main (int argc, char **argv);

/* Static buffers avoid heap allocation inside crt0 startup. */
#define NT31_MAX_ARGS 64
#define NT31_CMD_BUF_SIZE 4096

static char s_cmd_copy[NT31_CMD_BUF_SIZE];
static char *s_argv[NT31_MAX_ARGS + 1];

static int
nt31_parse_cmdline (const char *cmd, char **argv_out, int max_args)
{
  int argc = 0;
  size_t out_pos = 0;
  const char *p = cmd ? cmd : "";

  while (*p != '\0' && argc < max_args)
    {
      int in_quotes = 0;
      char *arg_start;

      while (*p == ' ' || *p == '\t')
        {
          ++p;
        }
      if (*p == '\0')
        {
          break;
        }
      if (out_pos + 1u >= NT31_CMD_BUF_SIZE)
        {
          break;
        }

      arg_start = &s_cmd_copy[out_pos];
      while (*p != '\0')
        {
          if (*p == '"')
            {
              in_quotes = !in_quotes;
              ++p;
              continue;
            }
          if (!in_quotes && (*p == ' ' || *p == '\t'))
            {
              break;
            }
          if (out_pos + 1u < NT31_CMD_BUF_SIZE)
            {
              s_cmd_copy[out_pos++] = *p;
            }
          ++p;
        }
      s_cmd_copy[out_pos++] = '\0';
      argv_out[argc++] = arg_start;
    }

  argv_out[argc] = NULL;
  return argc;
}

void
mainCRTStartup (void)
{
  const char *cmd = GetCommandLineA ();
  int argc = nt31_parse_cmdline (cmd, s_argv, NT31_MAX_ARGS);
  int exit_code = main (argc, s_argv);
  ExitProcess ((UINT)exit_code);
}

#else /* CUI_NT31_GUI_ENTRY */

extern int WINAPI WinMain (HINSTANCE hInstance, HINSTANCE hPrevInstance,
                           LPSTR lpCmdLine, int nCmdShow);

static char *
nt31_skip_program_name (char *cmd)
{
  int in_quotes = 0;
  if (!cmd)
    {
      return "";
    }
  while (*cmd != '\0')
    {
      if (*cmd == '"')
        {
          in_quotes = !in_quotes;
        }
      else if (!in_quotes && (*cmd == ' ' || *cmd == '\t'))
        {
          break;
        }
      ++cmd;
    }
  while (*cmd == ' ' || *cmd == '\t')
    {
      ++cmd;
    }
  return cmd;
}

void
WinMainCRTStartup (void)
{
  HINSTANCE hinst = GetModuleHandleA (NULL);
  LPSTR cmd = GetCommandLineA ();
  LPSTR args = nt31_skip_program_name (cmd);
  STARTUPINFOA si;
  int show_cmd = SW_SHOWDEFAULT;
  int exit_code;

  si.cb = sizeof (si);
  GetStartupInfoA (&si);
  if ((si.dwFlags & STARTF_USESHOWWINDOW) != 0u)
    {
      show_cmd = (int)si.wShowWindow;
    }

  exit_code = WinMain (hinst, NULL, args, show_cmd);
  ExitProcess ((UINT)exit_code);
}

#endif /* CUI_NT31_GUI_ENTRY */
