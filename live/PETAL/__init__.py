# SPDX-License-Identifier: GPL-3.0-only
# PETAL Remote Script for Ableton Live 11 / 12: the FM-1 running PETAL as a control surface.
# Copy this folder (PETAL) into your User Library's "Remote Scripts" folder, restart Live, and choose PETAL as a
# Control Surface (Settings > Link, Tempo & MIDI) with Input and Output "PETAL FM-1".
from .petal import Petal


def create_instance(c_instance):
    return Petal(c_instance)
