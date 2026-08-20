package com.environment.backend.task;

import com.baomidou.mybatisplus.core.conditions.update.LambdaUpdateWrapper;
import com.environment.backend.entity.Device;
import com.environment.backend.mapper.DeviceMapper;
import lombok.RequiredArgsConstructor;
import lombok.extern.slf4j.Slf4j;
import org.springframework.beans.factory.annotation.Value;
import org.springframework.scheduling.annotation.Scheduled;
import org.springframework.stereotype.Component;

import java.time.LocalDateTime;
import java.time.ZoneId;
import java.util.Date;
import java.util.List;

@Component
@Slf4j
@RequiredArgsConstructor
public class DeviceOfflineCheckTask {

    private final DeviceMapper deviceMapper;

    // 离线超时阈值（秒），默认120秒
    @Value("${device.offline.timeout:120}")
    private int offlineTimeout;

    @Scheduled(fixedDelay = 60000) // 每60秒执行一次
    public void checkOfflineDevices() {
        log.info("开始检查设备离线状态，超时阈值：{}秒", offlineTimeout);

        // 计算超时时间点
        LocalDateTime thresholdTime = LocalDateTime.now().minusSeconds(offlineTimeout);
        Date thresholdDate = Date.from(thresholdTime.atZone(ZoneId.systemDefault()).toInstant());

        // 查询所有在线且 last_seen 早于阈值的设备
        LambdaUpdateWrapper<Device> wrapper = new LambdaUpdateWrapper<>();
        wrapper.eq(Device::getStatus, 1)
                .lt(Device::getLastSeen, thresholdDate)
                .set(Device::getStatus, 0);

        int updated = deviceMapper.update(null, wrapper);
        if (updated > 0) {
            log.info("已将 {} 台设备置为离线", updated);
        }
    }
}