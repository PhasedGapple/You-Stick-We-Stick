## You Stick We Stick
Design Stickers, Get Stickers, Repeat.
## Demo
The demo is avaiable at: \
https://stickers.faked.my.id/
## What's misssing?
- I did not include a reviewer tool due to there being no way to even estimate how it will be.
- I did not include anything for fullfilling stickers, because we are not sure how that process would work.
## Compiling
First, install vcpkg with the configuration for your compiler and run the following command to install the packages.
```vcpkg install cpp-httplib[openssl] nlohmann-json libsodium sqlite3```
Then, compile the vcxproj project with your preferred compiler.
## Config
To run this, you have to make a file called **config.json** if you are compiling yourself. \
```
{
  "client-id": "YOUR-AUTH-ID",
  "client-secret": "I wont tell you",
  "redirect_uri": "http://localhost:7050/auth/oauth/callback -- change to your running url",
  "port": 7050
}
```
\
Client ID and secret are from auth.hackclub.com you can make an application by enabling developer mode. Redirect URI is a full link of where you will be sent after login, it must match the one set in HackClub Auth. Port is the port to run the site on.
## What can you currently do?
- You can submit projects, they just wont get reviewed.
- You can check out the faq on the index page. - You can see your most 3 recent projects on the dashboard home.
- You can see a concept of how it is supposed to look with this YSWS, this is the **main purpose** of this draft.
## Pictures
Adding when I'm on PC
## Assets
All required files for the app are in the static folder. Make sure the static folder also exists in the compiled application folder.
## Usage of AI
I used AI for some of the functions and recommendations for CSS and Javascript and DB recommendations.
