# SPDX-License-Identifier: Apache-2.0
"""Generate the X620 variant of the failed-message notification builder."""
from pathlib import Path
import sys

source = Path(sys.argv[1]).read_text()
anchor = 'if (failedMessages.size() > 0) {'
before, found, after = source.partition(anchor)
old = 'new NotificationCompat.Builder(context);'
if not found or after.count(old) != 1:
    sys.exit('Review the updated Messaging failure notification before building X620')

# The first message after installation may itself fail. Create the channel
# here so it does not depend on a previously received message.
channel = """
                    final String channelId = "messaging_failures";
                    com.android.messaging.util.NotificationsUtil.createNotificationChannel(
                            context, channelId, R.string.message_status_failed,
                            android.app.NotificationManager.IMPORTANCE_DEFAULT, null);"""
builder = 'new NotificationCompat.Builder(context, channelId).setOnlyAlertOnce(true);'
Path(sys.argv[2]).write_text(before + anchor + channel + after.replace(old, builder))
