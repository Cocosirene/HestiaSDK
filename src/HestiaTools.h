#pragma once
#include <Arduino.h>
#include <map>

/**
 * @file HestiaTools.h
 * @brief Generic utility module for Virgo / Hestia SDK.
 *
 * Provides:
 *   - named rearmable or one-shot timers,
 *   - an ISO-8601 timestamp utility with millisecond precision,
 *   - a compact JSON format for logging.
 *
 * This module DOES NOT MODIFY the behavior of existing components.
 * All functions are fully independent and can be called from any
 * part of the firmware.
 */

namespace HestiaTools {

  // ================================================================
  //  GENERIC TIMER
  // ================================================================
  /**
   * @brief Manage a named timer.
   *
   * Actions:
   *   - "oneshotInit"   → start a one-shot timer
   *   - "oneshot?"      → check if the one-shot has finished
   *   - "oneshotON?"    → check if the one-shot is currently active
   *   - "oneshotCancel" → cancel/reset the one-shot timer
   *   - "rearmable"     → auto-rearming periodic timer
   *
   * @return true if the action triggers a state change.
   */
  bool Tempo(String name, unsigned long tms, String action);

  /**
   * @brief Formatted readout of a timer.
   *
   * Actions:
   *   - "Timer"   → remaining time ("xx sec", "xx min")
   *   - "Elapsed" → time elapsed since initialization
   */
  String TempoRead(String name, String action);


  // ================================================================
  //  TIMESTAMP + JSON LOG
  // ================================================================
  /**
   * @brief Generate an ISO-8601 timestamp with millisecond precision.
   * Example: "2025-11-14T19:53:16.483Z"
   */
  String timeStampISO();

  /**
   * @brief Build a JSON log entry for the future HA console.
   *
   * @param msg Log message (e.g. "[Log] HeartBeat TICK")
   * @return JSON string: {"ts":"<iso>","msg":"<message>"}
   */
  String logJSON(const String& msg);

} // namespace HestiaTools
