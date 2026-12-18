package com.Itamadersomajinc.droiddesk.video;

import com.Itamadersomajinc.droiddesk.control.PositionMapper;

public interface VirtualDisplayListener {
    void onNewVirtualDisplay(int displayId, PositionMapper positionMapper);
}
