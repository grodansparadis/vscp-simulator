// btest.h
//
// This file is part of the VSCP (https://www.vscp.org)
//
// The MIT License (MIT)
//
// Copyright © 2000-2025 Ake Hedman, Grodans Paradis AB
// <info@grodansparadis.com>
//
// Permission is hereby granted, free of charge, to any person obtaining a copy
// of this software and associated documentation files (the "Software"), to deal
// in the Software without restriction, including without limitation the rights
// to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
// copies of the Software, and to permit persons to whom the Software is
// furnished to do so, subject to the following conditions:
//
// The above copyright notice and this permission notice shall be included in
// all copies or substantial portions of the Software.
//
// THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
// IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
// FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
// AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
// LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
// OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
// SOFTWARE.
//

#ifndef ___VSCP_BTEST_H
#define ___VSCP_BTEST_H

#include <vscp.h>

#include <guid.h>
#include <mdf.h>
#include <register.h>
#include <version.h>
#include <vscp-client-base.h>
#include <vscpunit.h>

#include <vscp-bootloader.h>
#include <vscp-firmware-level2.h>

#include "mainwindow.h"

#include <QApplication>
#include <QByteArray>
#include <QDateTime>
#include <QMainWindow>
#include <QMutex>
#include <QObject>
#include <QQueue>

#include <QSemaphore>
#include <atomic>
#include <condition_variable>
#include <deque>
#include <list>
#include <mutex>

#include <pthread.h>

#include <mustache.hpp>
#include <nlohmann/json.hpp>

#include "spdlog/sinks/rotating_file_sink.h"
#include "spdlog/spdlog.h"

#include "simulation1.h"
#include "simulation_blinky.h"

// https://github.com/nlohmann/json
using json = nlohmann::json;

using namespace kainjow::mustache;

// Register to be used for signals
Q_DECLARE_METATYPE(vscpEvent)
Q_DECLARE_METATYPE(vscpEventEx)

/// Application name used in titles and headers
#define APPNAME "VSCP Simulator"

// Version year.month.patch (VSCPSIM_VERSION_STR etc.), updated automatically
#include "vscpsim-version.h"

#define VSCPSIM_COPYRIGHT                                   \
  "Copyright © 2000-2026 Ake Hedman, Grodans Paradis AB, " \
  "https://www.grodansparadis.com"
#define VSCPSIM_COPYRIGHT_HTML                                            \
  "Copyright © 2000-2026 Åke Hedman, <a "                               \
  "href=\"mailto:info@grodansparadis.com\">Grodans Paradis AB</a><br><a " \
  "href=\"https://www.grodansparadis.com\">https://"                      \
  "www.grodansparadis.com</a>"


// home folder is used for storage of program configuration
// system folder holds databases etc
#ifdef WIN32
#define DEFAULT_HOME_FOLDER        "c:/programdata/vscp/btest/"
#define DEFAULT_VSCP_SYSTEM_FOLDER "c:/programdata/vscp/"
#else
#define DEFAULT_HOME_FOLDER        "~/.btest/"
#define DEFAULT_VSCP_SYSTEM_FOLDER "/var/lib/vscp/"
#endif

#define DEFAULT_CONNECT_TIMEOUT 5000

/*!
    Encapsulates VSCP works main settings
*/
class btest : public QApplication {

  Q_OBJECT

public:
  /*!
      btest
  */
  btest(int& argc, char** argv);

  /*!
      Destructor
  */
  ~btest();

  /*!
    Codes for mode we are in
  */
  /*!
    Simulations ("simulation" in the device section of the configuration
    file, or --simulation on the command line)
  */
  enum simulation {
    SIM_SIM1   = 1, // Buttons, checkboxes, radio buttons and sliders
    SIM_BLINKY = 2, // The VSCP blinky node
  };

  /*!
    Simulation code from a name ("sim1", "blinky") or a number
    @param str Name or number
    @return Simulation code, or zero if unknown
  */
  static uint8_t simulationFromString(const std::string& str);

  enum mode {
    FIRMWARE   = 0,
    BOOTLOADER = 0xff,
  };

  /*!
    Run the workerthread (simulation)
    @return VSCP_ERROR_SUCCESS if all is OK
  */
  int startWorkerThread(void);

  /*!
    Stop the workerthread (simulation)
    @return VSCP_ERROR_SUCCESS if all is OK
  */
  int stopWorkerThread(void);

  /*!
      Load configuration settings from disk
  */
  void loadProgramSettings(void);

  /*!
      Save configuration settings to disk
  */
  void writeProgramSettings(void);

  /*!
    Load file for firmware configuration
    @param path Path to configuration path
    @return VSCP_ERROR_SUCCESS if all is OK
  */
  int loadFirmwareConfig(QString& path);

  /*!
    Get min window
    @return Pointer to main window
  */
  MainWindow* getMainWindow(void);

  void receiveCallback(vscpEventEx& ex, void* pobj);

  /*!
    Get event ex from input queue

    @param ex Event that gets the received event
    @param timeout Time in milliseconds to wait for an event.
    @return VSCP_ERROR_SUCCESS if an event was received,
            VSCP_ERROR_FIFO_EMPTY if none arrived in time.
  */
  int getEventEx(vscpEventEx& ex, uint32_t timeout = 10);

  /*!
    Send an event on the active interface
    @param ex Event to send
    @return VSCP_ERROR_SUCCESS if all is OK
  */
  int sendEvent(vscpEventEx& ex);

  /*!
    Build the JSON configuration for the client from the interface
    settings (config file "interface" object or command line options).
    @return JSON configuration given to CVscpClient::initFromJson()
  */
  json getClientConfig(void);

  /*!
    Check that the interface type is one the simulator supports
    @param type Interface type (socketcan, tcpip, udp, multicast, ws1, ws2, mqtt)
    @return true if supported on this platform
  */
  static bool isSupportedInterface(const QString& type);

  /// Operations table handed to the VSCP level II firmware
  static const vscp_frmw2_ops_t s_firmwareOps;

  // ========================================================================
  //                        Simulation handlers
  // ========================================================================

  /*!
    Initialize simulation data
    @return True on success, false on failure
  */
  bool initSimulationData(void);

  /*!
    Read register for simulation 1
    @param page Page to read from
    @param reg Register to read from
    @param pval Pointer to value that will get result
    @return VSCP_ERROR_SUCCESS if all is OK. VSCP_ERROR_INDEX_OOB is returned when trying
    to read a register that does not exist. This error is actually a warning.
  */
  int readRegister_sim1(uint16_t page, uint32_t reg, uint8_t* pval);

  /*!
    Write register for simulation 1
    @param page Page to write to
    @param reg Register to write to
    @param val value that should be written
    @return VSCP_ERROR_SUCCESS if all is OK. VSCP_ERROR_INDEX_OOB is returned when trying
    to read a register that does not exist. This error is actually a warning.
  */
  int writeRegister_sim1(uint16_t page, uint32_t reg, uint8_t val);

  /*!
    report DM content
    @return VSCP_ERROR_SUCCESS if all is OK
  */
  int reportDM_sim1(void);

  /*!
    Slider has moved by user.
    This method distribute to a handler for the active simulation
    @param idx Slider idex 0-9
    @param value Current value of slider
    @return VSCP_ERROR_SUCCESS if all is OK
  */
  int writeSliderValue(uint8_t idx, int value);

  /*!
    Slider has moved by user and smulation handle it.
    @param idx Slider index 0-9
    @param value Current value of slider
    @return VSCP_ERROR_SUCCESS if all is OK
  */
  int writeSliderValue_sim1(uint8_t idx, int value);

  /*!
    Button press has occured in sim interface
    @param idx Slider index 0-9
    @return VSCP_ERROR_SUCCESS if all is OK
  */
  int buttonPress(int idx);

  /*!
    Button press handler for sim1
    @param idx Slider index 0-9
    @return VSCP_ERROR_SUCCESS if all is OK
  */
  int buttonPress_sim1(int idx);

  /*!
    Checkbox clicked in sim interface
    @param idx Checkbox index 0-9
    @param checked True if checked, false if unchecked
    @return VSCP_ERROR_SUCCESS if all is OK
  */
  int checkboxClick(int idx, bool checked);

  /*!
    Simulation handler for checkbox clicked
    @param idx Checkbox index 0-9
    @param checked True if checked, false if unchecked
    @return VSCP_ERROR_SUCCESS if all is OK
  */
  int checkboxClick_sim1(int idx, bool checked);

  /*!
    Radio button clicked in sim interface
    @param idx Radiobutton index 0-9
    @param checked True if checked, false if unchecked
    @return VSCP_ERROR_SUCCESS if all is OK
  */
  int radioClick(int idx, bool checked);

  /*!
    Simulation handler for radiobutton clicked
    @param idx Checkbox index 0-9
    @param checked True if checked, false if unchecked
    @return VSCP_ERROR_SUCCESS if all is OK
  */
  int radioClick_sim1(int idx, bool checked);

  // ------------------------------------------------------------------------
  //                        Blinky simulation
  // ------------------------------------------------------------------------

  /*!
    Snapshot of the blinky state for the user interface
  */
  struct BlinkyState {
    bool led;
    bool blinking;
    bool button;
    uint8_t control;
    uint16_t interval;
    uint32_t counter;
    uint8_t zone;
    uint8_t subzone;
    uint8_t button_zone;
    uint8_t button_subzone;
  };

  /// Set up the blinky storage, defaults and stored registers
  void initBlinky(void);

  /// Blinky register defaults (the nickname is kept). DM cleared.
  void setBlinkyDefaults(simulation_blinky_t* pblinky);

  int readRegister_blinky(uint16_t page, uint32_t reg, uint8_t* pval);
  int writeRegister_blinky(uint16_t page, uint32_t reg, uint8_t val);

  /*!
    Called about every 10 ms from the worker thread: blinks the LED, runs
    the millisecond counter and saves changed stored registers.
  */
  void tickBlinky(void);

  /*!
    The blinky button was pressed or released in the user interface
    @param bPressed True when pressed, false when released
  */
  void blinkyButton(bool bPressed);

  /*!
    Turn the LED on or off
    @param bOn New state
    @param bSendEvent Send ON/OFF (register write and DM action do, the
                      blinking does not)
  */
  void setBlinkyLed(bool bOn, bool bSendEvent);

  /// Decision matrix action for blinky
  int dmAction_blinky(uint8_t action, uint8_t param);

  /// Get a snapshot of the blinky state (thread safe)
  BlinkyState getBlinkyState(void);

  /// Send a Level I style event with three data bytes from the node
  int sendNodeEvent(uint16_t vscp_class, uint16_t vscp_type, uint8_t d0, uint8_t d1, uint8_t d2);

  /// File the blinky stored registers are kept in
  QString blinkyStoreFile(void);
  void loadBlinkyStore(simulation_blinky_t* pblinky);
  void saveBlinkyStore(simulation_blinky_t* pblinky);

  // ------------------------------------------------------------------------

  /*!
    Decision matrix action from the firmware, handed to the active simulation
  */
  int dmAction(uint8_t action, const uint8_t* pparam);

  /*!
    Restore defaults (0x55/0xAA to standard register 0xA2)
  */
  int restoreDefaults(void);

  /*!
    Periodic work for the active simulation, called from the worker thread
  */
  void simulationTick(void);

  // ========================================================================
  //                         Firmware callbacks
  // ========================================================================

  /*!
    Read register content
    @param page Page to read content from.
    @param reg Register to read.
    @param pval Pointer to variable that will get register content on success.
    @return VSCP_ERROR_SUCCESS on OK. VSCP_ERROR_INDEX_OOB is returned when trying
    to read a register that does not exist. This error is actually a warning.
  */
  int readRegister(uint16_t page, uint32_t reg, uint8_t* pval);

  /*!
    Write register content
    @param page Page to read content from.
    @param reg Regsiter to read.
    @param val Value to write to register.
    @return VSCP_ERROR_SUCCESS on OK. VSCP_ERROR_INDEX_OOB is returned when trying
    to read a register that does not exist. This error is actually a warning.
  */
  int writeRegister(uint16_t page, uint32_t reg, uint8_t val);

  int receivedSegCtrlHeartBeat(uint16_t segcrc, uint32_t tm);

  int newNodeOnline(uint16_t nickname);

  int newNodeOnline(cguid& guid);

  int reportDM(void);

  int reportEventsOfInterest(void);

  int standardRegHasChanged(uint32_t stdreg);

  /*!
    Get URL for MDF (max 43 characters in length)
  */
  int getMdfUrl(uint8_t* const purl);

  /*!
    Send embedded MDF if one is available
  */
  int sendEmbeddedMDF(void);

  // ========================================================================
  //                         Bootloader callbacks
  // ========================================================================

  void vscpboot_goApplication(void);

  int vscpboot_init_hardware(void);

  int vscpboot_release_hardware(void);

  uint8_t vscpboot_getBootFlag(void);

  int vscpboot_setBootFlag(uint8_t bootflag);

  void vscpboot_reboot(void);

  vscpboot_config_t* vscpboot_getConfig(void);

  uint8_t* vscpboot_getGUID(void);

  int vscpboot_isMemTypeValid(uint8_t type);

  int vscpboot_isMemBankValid(uint8_t bank);

  int vscpboot_programBlock(const uint8_t* pblock, uint8_t type, uint8_t bank);

  crc vscpboot_calcPrgCrc(void);

  int vscpboot_sendEventEx(vscpEventEx* pex);

  int vscpboot_getEventEx(vscpEventEx* pex);

  //void vscpboot_deleteEventEx(vscpEventEx** pex);

  // ========================================================================
  // ========================================================================

  // ------------------------------------------------------------------------
  // Global Configuration information below
  //   This info is read from a configuration file
  //   at startup and saved on close. The configuration
  //   file should be placed in the home folder.
  // ------------------------------------------------------------------------

  // ------------------------------------------------------------------------

  /*!
    Flag for workerthread execution
    Set to false to end execution of thread
  */
  std::atomic<bool> m_bRun;

  /*!
    If end normal is true the application will end,
    if not the workerthread will be restarted and
    also the application will start again. This is
    used for RESET and REBOOT commands.
  */
  bool m_bEndNormal;

  /*!
    The bootflag controls what code that is executed
    it is zero if the application code should be executed
    and non-zero if the bootloader should be started.
  */
  uint8_t m_bootflag;

  // Path to configuration file
  QString m_configpath;

  /*!
    Bootloader configuration
  */
  vscpboot_config_t m_bootloader_cfg;

  /*!
    Firmware configuration
  */
  vscp_frmw2_firmware_config_t m_firmware_cfg;

  /*!
    Worker thread
    This thread do the actual work. It can be a
    device in bootmode or a running firmware device
    depending on the value of the bootflag.
  */
  pthread_t m_threadWork;
  bool m_bThreadStarted; // pthread_t is not a number on every platform

  /// Folder used for configuration
  /// Linux: ~/.configure/VSCP/(btest.conf)
  QString m_configFolder;

  /// Folder for writeable data
  /// Linux: ~/.local/share/vscp/btest
  QString m_shareFolder;

  // Folder used for VSCP files like db's
  // Linux:
  // vscp/drivers/level1 - contain level one drivers
  // vscp/drivers/level2 - contain level two drivers
  // Windows:
  // c:/program data/vscp/drivers/level1
  // c:/program data/vscp/drivers/level2
  QString m_vscpHomeFolder;

  /*!
   Active simulation
  */
  uint8_t m_nSimulation;

  /// Pointer to active simulation structure
  void* m_pSim;

  /// Protects the simulation data (worker thread and user interface)
  std::recursive_mutex m_mutexSim;

  /*!
    The communication interface
  */
  CVscpClient* m_pClient;

  /// Timeout for connect in milliseconds
  uint32_t m_timeoutConnect;

  /// protects receive queue
  std::mutex m_mutexReceiveQueue;
  std::condition_variable m_cvReceiveQueue;

  /*!
    Queue holding received events
  */
  std::deque<vscpEventEx> m_inqueue;

  /// Max number of events waiting in the receive queue
  static const size_t MAX_INQUEUE = 2000;

  // ---------------------------------------------------

  /// Interface
  QString m_interface;

  /// Configuration String
  QString m_config;

  std::deque<std::string> m_configVector;

  /// GUID
  // cguid m_guid;

  /// Host
  QString m_host;

  /// Port
  uint16_t m_port;

  /// User
  QString m_user;

  /// Password
  QString m_password;

  /*!
    Interface settings from the configuration file ("interface" object).
    Everything except "type" is handed to the client's initFromJson(),
    so any setting the client supports can be used.
  */
  json m_interfaceConfig;

  //**************************************************************************
  //                            LOGGER (SPDLOG)
  //**************************************************************************

  bool m_bEnableFileLog;
  spdlog::level::level_enum m_fileLogLevel;
  std::string m_fileLogPattern;
  std::string m_fileLogPath;
  uint32_t m_maxFileLogSize;
  uint16_t m_maxFileLogFiles;

  bool m_bEnableConsoleLog;
  spdlog::level::level_enum m_consoleLogLevel;
  std::string m_consoleLogPattern;

  // Maps (page + register) to pointer to widgetitem
  std::map<uint32_t, QListWidgetItem*> m_regmap;

  // Initial register values, but only ones != 0
  std::set<uint8_t> m_initial_value;

signals:

  /// Data received from callback
  void dataReceived(vscpEventEx* pex);

  /// Simulation checkbox value changed
  void checkValueChanged(int idx, bool value);

  /// Set slider value of slider in mainwindow
  void sliderValueChanged(int idx, uint8_t value);

  /// Simulation radio button value changed
  void radioValueChanged(int idx, bool value);

  /// Background color changed
  void backgroundColorChanged(uint32_t color);

  /// Init registers  (VSCP_LEVEL1)
  void initRegisters(std::set<uint32_t>& regset, uint8_t level);

  /// Update register list
  void updateRegister(uint32_t offset, uint16_t page, uint8_t value);

  /// Update title on main window
  void updateWindowsTitle(int mode);
};

#endif // ___VSCP_BTEST_H
