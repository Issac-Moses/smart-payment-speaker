# MacroDroid Setup Guide (BharatPe App Notification to Supabase)

This guide shows you how to intercept a **BharatPe App Notification** and send the amount directly to your Supabase Database using MacroDroid.

## Prerequisites
1. Download **MacroDroid** from the Google Play Store on the Android device that receives BharatPe notifications.
2. Have your Supabase **Project URL** and **Anon API Key** ready.
3. Make sure the BharatPe app is allowed to send notifications on your phone.

## Step 1: Create a New Macro
1. Open MacroDroid and tap **Add Macro** (the big plus button).
2. Enter a name at the top (e.g., "BharatPe to Speaker").

## Step 2: Add the Trigger (Notification Received)
1. Tap the **+** button in the **Triggers** section (red).
2. Go to **Device Events** > **Notification Received**.
3. Select **Select Application(s)** and tap **OK**.
4. Scroll down and check the box next to **BharatPe** (or BharatPe for Merchants). Tap **OK**.
5. In the **Text Content** section, select **Contains**.
6. Type the exact word that indicates a successful payment (e.g., `Received` or `₹`). Leave the rest blank to capture any amount.

## Step 3: Extract the Amount (Local Variables)
BharatPe notifications typically look like: "Received ₹500 from John". We need to extract the "500".

1. Go to the **Local Variables** tab (at the bottom of the macro screen).
2. Tap **+** to add a new variable. Name it `payment_amount`, Type: `String`.
3. Tap **+** to add another variable. Name it `notification_time`, Type: `String`. *(We will use time as a transaction ID fallback if the notification doesn't provide one).*
4. Now, go back to the **Actions** tab (blue) and tap **+**.
5. Go to **MacroDroid Specific** > **Set Variable**.
6. Select `payment_amount` and set its value using **Extract Text (Regex)** from the `[notification_title]` or `[notification_ticker]` (whichever contains the text). Usually, `[notification_title]` is best.
   *   Regex pattern: `(?:Rs\.|₹)\s*(\d+(?:\.\d{1,2})?)`
   *   *This will look for Rs. or ₹, and grab the numbers (like "500" or "500.50") that come immediately after it.*
7. Add another **Set Variable** action for `notification_time`.
   *   Source: `[system_time]` (This gives a unique timestamp to prevent duplicates).

## Step 4: Send to Supabase (HTTP POST Action)
1. In the **Actions** section, tap **+**.
2. Go to **Connectivity** > **HTTP Request**.
3. **HTTP Method**: Select `POST`.
4. **URL**: Enter your Supabase REST endpoint:
   `https://YOUR_PROJECT_ID.supabase.co/rest/v1/payments`
5. **Headers**: Add the following three headers:
   *   Header 1: `apikey` -> `YOUR_ANON_KEY`
   *   Header 2: `Authorization` -> `Bearer YOUR_ANON_KEY`
   *   Header 3: `Content-Type` -> `application/json`
6. **Body**: Select `JSON` and enter the following exactly:
   ```json
   {
     "amount": {v=payment_amount},
     "transaction_id": "{v=notification_time}",
     "raw_message": "[notification_title] - [notification_text]"
   }
   ```
7. Check the **Block next action until complete** box.
8. Tap **OK** to save the action.

## Step 5: Save and Test
1. Save the Macro (bottom right button).
2. Test it by doing a ₹1 test transfer to your BharatPe QR code.
3. Check your Supabase database — you should see a new row in the `payments` table!
