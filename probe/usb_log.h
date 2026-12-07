#ifndef FH1_USB_LOG_H
#define FH1_USB_LOG_H

/* Opens the root of the first USB mass-storage device and overwrites the
 * diagnostic log. No console memory or title files are modified. */
int FH1UsbLogOpen(void);
int FH1UsbLogOpenAppend(void);
int FH1UsbLogWrite(const char *line);
void FH1UsbLogClose(void);

#endif
