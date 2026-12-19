#include "ofApp.h"

//--------------------------------------------------------------
void ofApp::setup(){
	ofSetFrameRate(60);
	ofBackground(255, 180, 180);
	ofEnableAlphaBlending();

	ofDirectory games_dir = ofDirectory("games");
	games_folder_path = games_dir.getAbsolutePath();
	//cout << games_folder_path << endl;


	ofSetWindowTitle("dream_launcher_app");

	background.setup();

	info.clear();
	icons.clear();
	loadXML();

	returnSound.play();

	selectionAnimationTime = 0.2f;
	selectionAnimationTimer = 0;

	curSelection = (int)ofRandom(icons.size());

	canSelectGame = true;

	//icon basic settings
	for (int i = 0; i < icons.size(); i++) {
		icons[i].animCurve = 1;
		icons[i].idTestNum = i;
	}

	//info basic settings
	for (int i = 0; i < info.size(); i++) {
		info[i].titleFont = &titleFont;
		info[i].byLineFont = &byLineFont;
		info[i].infoFont = &infoFont;
	}

	//logo.load("dba_noText-01_small_white.png");



	cycleSelection(curSelection, curSelection);

}
//--------------------------------------------------------------
void ofApp::loadXML() {
	ofXml xml;
	if (xml.load("games.xml") == false) {
		cout << "bad games xml file" << endl;
		return;
	}

	confirm_keys.clear();
	left_keys.clear();
	right_keys.clear();

	// Ensure there are at least 8 tiles, repeating the full set as many times as needed.
	while (icons.size() < 8) {
		//go through the games
		xml.setTo("GAME[0]");
		do {
			GameIcon thisIcon;
			thisIcon.iconPic.load("images/" + xml.getValue<string>("ICON"));

			GameInfo thisGameInfo;
			string gameTitle = xml.getValue<string>("TITLE");
			string byLine = xml.getValue<string>("CREDITS");
			string infoText = xml.getValue<string>("INFO");
			string path = xml.getValue<string>("EXE_PATH");
			string params = "";
			if (xml.exists("PARAMS")) {
				params = xml.getValue<string>("PARAMS");
			}
			thisGameInfo.setup(gameTitle, byLine, infoText, path, params);
			thisGameInfo.screenshot.load("images/" + xml.getValue<string>("SCREENSHOT"));
			if (xml.exists("IS_WEB")) {
				if (xml.getValue<bool>("IS_WEB")) {
					thisGameInfo.isWeb = true;
				}
			}

			icons.push_back(thisIcon);
			info.push_back(thisGameInfo);
		} while (xml.setToSibling());
	
		xml.setToParent();
	}

	//other settings
	if (xml.load("settings.xml") == false) {
		cout << "bad settings file" << endl;
		return;
	}
	xml.setTo("SETTINGS");
	background.bgGray = xml.getValue<int>("BG_GRAY");
	background.bgAlpha = xml.getValue<int>("BG_ALPHA");

	xml.setTo("BG_COLORS");
	xml.setTo("BG_COLOR[0]");
	do {
		string hex = xml.getValue<string>("VAL");
		//cout << " bg color: " << hex << endl;

		unsigned int r, g, b, a = 255; // Default alpha to 255
		std::stringstream ss;
		ss << std::hex;

		// Parse red, green, blue
		ss << hex.substr(1, 2); ss >> r; ss.clear();
		ss << hex.substr(3, 2); ss >> g; ss.clear();
		ss << hex.substr(5, 2); ss >> b;

		// If alpha channel exists, parse it
		if (hex.length() == 9) {
			ss.clear();
			ss << hex.substr(7, 2); ss >> a;
		}

		//cout << "  " << r << " , " << g << " , " << b << " , " << a << endl;

		background.colors.push_back( ofColor(r, g, b, a) );

		
	} while (xml.setToSibling());
	xml.setToParent();
	xml.setToParent();

	bottomMessageText = xml.getValue<string>("BOTTOM_MESSAGE");

	string logo_path = "ui_images/" + xml.getValue<string>("LOGO_IMG");
	logo.load(logo_path);

	string logo_path2 = "ui_images/" + xml.getValue<string>("LOGO_IMG_2");
	logo2.load(logo_path2);

	//keys
	xml.setTo("KEY_LEFT");
	xml.setTo("KEY[0]");
	do {
		int key_val = xml.getValue<int>("VAL");
		if (key_val == 0) {
			string val_s = xml.getValue<string>("VAL");
			if (val_s.length() > 0) {
				key_val = (int)val_s[0];
			}
		}
		left_keys.push_back(key_val);

	} while (xml.setToSibling());
	xml.setToParent();
	xml.setToParent();

	xml.setTo("KEY_RIGHT");
	xml.setTo("KEY[0]");
	do {
		int key_val = xml.getValue<int>("VAL");
		if (key_val == 0) {
			string val_s = xml.getValue<string>("VAL");
			if (val_s.length() > 0) {
				key_val = (int)val_s[0];
			}
		}
		right_keys.push_back(key_val);
		cout << "right push: " << key_val << endl;

	} while (xml.setToSibling());
	xml.setToParent();
	xml.setToParent();

	xml.setTo("KEY_CONFIRM");
	xml.setTo("KEY[0]");
	do {
		int key_val = xml.getValue<int>("VAL");
		if (key_val == 0) {
			string val_s = xml.getValue<string>("VAL");
			if (val_s.length() > 0) {
				key_val = (int)val_s[0];
			}
		}
		confirm_keys.push_back(key_val);
		cout << "confirm push: " << key_val << endl;

	} while (xml.setToSibling());
	xml.setToParent();
	xml.setToParent();

	confirm_with_click = xml.getValue<string>("CONFIRM_WITH_CLICK") == "TRUE";
	
	/*cout << "OF_KEY_UP :" << OF_KEY_UP << endl;
	cout << "OF_KEY_DOWN :" << OF_KEY_DOWN << endl;
	cout << "OF_KEY_LEFT :" << OF_KEY_LEFT << endl;
	cout << "OF_KEY_RIGHT :" << OF_KEY_RIGHT << endl;
	cout << "OF_KEY_BACKSPACE :" << OF_KEY_BACKSPACE << endl;
	cout << "OF_KEY_RETURN :" << OF_KEY_RETURN << endl;*/


	//colors
	selectTextColHex = ofHexToInt(xml.getValue<string>("SELECT_HEX_COL"));
	gameTitleColHex = ofHexToInt(xml.getValue<string>("TITLE_HEX_COL"));
	gameInfoColHex = ofHexToInt(xml.getValue<string>("INFO_HEX_COL"));
	bottomTextColHex = ofHexToInt(xml.getValue<string>("BOTTOM_MESSAGE_HEX_COL"));
	outlineColHex = ofHexToInt(xml.getValue<string>("OUTLINE_HEX_COL"));

	//fonts
	titleFont.setup("fonts/"+xml.getValue<string>("TITLE_FONT"), xml.getValue<int>("TITLE_FONT_SIZE"));
	byLineFont.setup("fonts/" + xml.getValue<string>("BY_LINE_FONT"), xml.getValue<int>("BY_LINE_FONT_SIZE"));
	infoFont.setup("fonts/" + xml.getValue<string>("INFO_FONT"), xml.getValue<int>("INFO_FONT_SIZE"));
	infoFont.waveSize = 3;

	bottomInfoFont.load("fonts/" + xml.getValue<string>("BOTTOM_FONT"), xml.getValue<int>("BOTTOM_FONT_SIZE"));

	topText.setup(xml.getValue<string>("TOP_TEXT_MESSAGE"), "fonts/"+xml.getValue<string>("TOP_TEXT_FONT"), xml.getValue<int>("TOP_TEXT_FONT_SIZE") );

	//audio
	moveSound.load("sounds/" + xml.getValue<string>("MOVE_SOUND"));
	selectSound.load("sounds/" + xml.getValue<string>("SELECT_SOUND"));
	returnSound.load("sounds/" + xml.getValue<string>("RETURN_SOUND"));

	//placement
	selectGameY = xml.getValue<float>("SELECT_GAME_Y");

	iconY = xml.getValue<float>("ICON_Y");
	iconYSpacing = xml.getValue<float>("ICON_Y_SPACING");
	iconXSpacing = xml.getValue<float>("ICON_X_SPACING");
	iconSpacingCurve = xml.getValue<float>("ICON_SPACING_CURVE");

	float gameInfoTextY = xml.getValue<float>("GAME_INFO_TEXT_Y_START");
	float gameTextX = xml.getValue<float>("GAME_TEXT_X");
	float gameTextW = xml.getValue<float>("GAME_TEXT_W");
	float gameTextByLineSpacing = xml.getValue<float>("GAME_TEXT_BY_LINE_SPACING");
	float gameTextInfoSpacing = xml.getValue<float>("GAME_TEXT_INFO_SPACING");
	float screenshotW = xml.getValue<float>("SCREEN_SHOT_WIDTH");
	float screenshotX = xml.getValue<float>("SCREEN_SHOT_X");
	float screenshotY = xml.getValue<float>("SCREEN_SHOT_Y");
	bool use_text_for_general_info = xml.getValue<string>("USE_IMAGE_FOR_DREAMHOUSE_INFO") == "TRUE";
	cout << "ima do " << use_text_for_general_info << endl;
	for (int i = 0; i < info.size(); i++) {
		info[i].textStartYPrc = gameInfoTextY;
		info[i].textXPrc = gameTextX;
		info[i].textWPrc = gameTextW;
		info[i].textByLineYSpacingPrc = gameTextByLineSpacing;
		info[i].textInfoYSpacingPrc = gameTextInfoSpacing;
		info[i].screenshotW = screenshotW;
		info[i].screenshotXPrc = screenshotX;
		info[i].screenshotYPrc = screenshotY;
		info[i].show_image_for_general_info = use_text_for_general_info;
	}

	float icon_w = xml.getValue<float>("ICON_WIDTH");
	float icon_h = xml.getValue<float>("ICON_HEIGHT");
	for (int i = 0; i < icons.size(); i++) {
		icons[i].icon_w = icon_w;
		icons[i].icon_h = icon_h;
	}

	logoPos.x = xml.getValue<float>("LOGO_X");
	logoPos.y = xml.getValue<float>("LOGO_Y");
	logoScale = xml.getValue<float>("LOGO_SCALE");
	logoScale2 = xml.getValue<float>("LOGO_SCALE_2");
	logoPos2.x = xml.getValue<float>("LOGO_X_2");
	logoPos2.y = xml.getValue<float>("LOGO_Y_2");
	bottomTextPos.x = xml.getValue<float>("BOTTOM_TEXT_X");
	bottomTextPos.y = xml.getValue<float>("BOTTOM_TEXT_Y");

	if (xml.getValue<string>("HIDE_CONSOLE") == "TRUE") {
		FreeConsole();	//hides the console
	}

	use_relative_path = xml.getValue("USE_RELATIVE_PATH") == "TRUE";

	closeAfterLaunchingGame = xml.getValue<string>("CLOSE_AFTER_GAME_LAUNCH") == "TRUE";
	cout << "close after launch " << closeAfterLaunchingGame << endl;

}


//--------------------------------------------------------------
void ofApp::update(){
	for (int i = 0; i < icons.size(); i++) {
		icons[i].update();
	}

	selectionAnimationTimer += ofGetLastFrameTime();

	background.update();
}

//--------------------------------------------------------------
void ofApp::draw(){

	//background
	background.draw();

	float overall_draw_scale = (float)ofGetWidth() / (float)SCREEN_W;
	float new_window_w = ((float)SCREEN_W * overall_draw_scale);
	float new_window_h = ((float)SCREEN_H * overall_draw_scale);
	float letter_box_h = (ofGetHeight() - new_window_h) / 2.0f;

	ofPushMatrix();	//start scale_matrix
	ofTranslate(0, letter_box_h);
	ofScale(overall_draw_scale, overall_draw_scale);

	ofColor bottomTextCol;
	bottomTextCol.setHex(bottomTextColHex);


	
	//logo - right
	ofSetColor(bottomTextCol);
	ofPushMatrix();
	ofTranslate(SCREEN_W * logoPos2.x, SCREEN_H * logoPos2.y);
	ofScale(logoScale2, logoScale2);
	ofRotate(-ofMap(sin(ofGetElapsedTimef()), -1, 1, -10, -25));
	logo2.draw(-logo2.getWidth() / 2, -logo2.getHeight() / 2);
	ofPopMatrix();

	//top text
	ofSetHexColor(selectTextColHex);
	topText.draw(SCREEN_W / 2, SCREEN_H * selectGameY);

	//icons
	for (int i = 0; i < icons.size(); i++) {
		icons[i].draw(outlineColHex);
	}

	//game info
	float selectionAnimPrc = selectionAnimationTimer / selectionAnimationTime;
	selectionAnimPrc = MIN(selectionAnimPrc, 1);
	//draw the info for this game, crossfading when the seleciton changes
	info[curSelection].draw(255 * selectionAnimPrc, gameTitleColHex, gameInfoColHex, outlineColHex);

	if (selectionAnimPrc < 1.0) {
		info[oldSelection].draw(255 * (1.0 - selectionAnimPrc), gameTitleColHex, gameInfoColHex, outlineColHex);
	}

	//bottom stuff
	float zeno = 0.1;
	if (info[curSelection].is_general_info) {
		bottomTextAlpha *= (1.0-zeno);
	}
	else {
		bottomTextAlpha = (1.0-zeno) * bottomTextAlpha +  (zeno)*255.0;
	}
	if (info[curSelection].show_image_for_general_info == false) {
		bottomTextAlpha = 255;
	}
	bottomTextCol.a = bottomTextAlpha;

	//logo - left
	ofSetColor(bottomTextCol);
	ofPushMatrix();
	ofTranslate(SCREEN_W * logoPos.x, SCREEN_H * logoPos.y);
	ofScale(logoScale, logoScale);
	ofRotate( ofMap( sin(ofGetElapsedTimef()), -1, 1, -10, -25) );
	logo.draw(-logo.getWidth() / 2, -logo.getHeight() / 2);
	ofPopMatrix();

	//info
	//ofSetHexColor(bottomTextColHex);
	float bottom_text_w = bottomInfoFont.stringWidth(bottomMessageText);
	bottomInfoFont.drawString(bottomMessageText, SCREEN_W * bottomTextPos.x - bottom_text_w/2, SCREEN_H * bottomTextPos.y);

	ofPopMatrix();	//end scale matrix

	ofSetColor(0);
	ofFill();
	ofDrawRectangle(0, 0, ofGetWidth(), letter_box_h);
	ofDrawRectangle(0, ofGetHeight()-letter_box_h, ofGetWidth(), letter_box_h);
}

//--------------------------------------------------------------
void ofApp::cycleSelection(int _oldSelection, int newSelection) {
	
	curSelection = newSelection;
	oldSelection = _oldSelection;

	selectionAnimationTimer = 0;

	//cout << "going from "<<oldSelection << " to " << curSelection << endl;

	bool goingUp = (oldSelection + 1) % icons.size() == curSelection;
	
	//set the positions
	for (int i = 0; i < icons.size(); i++) {
		int endOrder = getRelativeIconOrder(i);
		int startOrder = getRelativeIconOrder(i - 1);
		if (goingUp) {
			startOrder = getRelativeIconOrder(i + 1);
		}
		icons[i].startPos = getIconPos( startOrder );
		icons[i].endPos = getIconPos(endOrder);

		//dumb error checking
		if ((icons[i].startPos.x < 0 && icons[i].endPos.x > SCREEN_W) || (icons[i].startPos.x > SCREEN_W && icons[i].endPos.x < 0)) {
			icons[i].startPos = icons[i].endPos;
		}

		//kick it off
		icons[i].startAnimation(selectionAnimationTime);
	}


}

//--------------------------------------------------------------
int ofApp::getRelativeIconOrder(int iconID) {
	int relativePos = iconID - curSelection;
	if (relativePos < -4) {
		relativePos += icons.size();
	}
	if (relativePos > 4) {
		relativePos -= icons.size();
	}
	return relativePos;
}

//--------------------------------------------------------------
//0 is center
ofVec2f ofApp::getIconPos(int slotNum) {
	ofVec2f pos;
	pos.y = SCREEN_H * iconY - abs(slotNum) * SCREEN_H * iconYSpacing;
	
	float distPrc = (float)slotNum / 3.0;
	float curvePrc = powf(abs(distPrc), iconSpacingCurve);
	float spacing = SCREEN_W * iconXSpacing;
	if (slotNum < 0)	spacing *= -1;
	pos.x = SCREEN_W / 2 + curvePrc * spacing;

	return pos;
}

//--------------------------------------------------------------
void ofApp::keyPressed(int key) {
	//cout << "ya pressed " << key << endl;
	//this command is used by the autohotkey script and is called whenever the app is given focus
	if (key == 'R') {
		cout << "better resize" << endl;
		returnSound.play();
		if (isFullScreened() == false) {
			ofToggleFullscreen();
		}
		canSelectGame = true;
	}

	//trying out just killing all input if the autohotkey script hasn't told us it's OK
	if (!canSelectGame) {
		return;
	}

	bool left_pressed = false;
	for (int i = 0; i < left_keys.size(); i++)	if (key == left_keys[i]) left_pressed = true;
	if (left_pressed) {
		cycleSelection(curSelection, (curSelection + icons.size() - 1) % icons.size());
		background.offsetInt--;
		moveSound.play();
	}
	bool right_pressed = false;
	for (int i = 0; i < right_keys.size(); i++)	if (key == right_keys[i]) right_pressed = true;
	if (right_pressed) {
		cycleSelection(curSelection, (curSelection + 1) % icons.size());
		background.offsetInt++;
		moveSound.play();
	}


	bool confirm_pressed = false;
	for (int i = 0; i < confirm_keys.size(); i++)	if (key == confirm_keys[i]) confirm_pressed = true;

	if (confirm_pressed) {
		attempt_launch_game();
	}

	//testing. should this be removed?
	if (key == 'f') {
		ofToggleFullscreen();
	}

	
}

//--------------------------------------------------------------
void ofApp::keyReleased(int key){

}

//--------------------------------------------------------------
void ofApp::mouseMoved(int x, int y ){

}

//--------------------------------------------------------------
void ofApp::mouseDragged(int x, int y, int button){

}

//--------------------------------------------------------------
void ofApp::mousePressed(int x, int y, int button){
	if (confirm_with_click && (button == 0 || button == 2)) {
		attempt_launch_game();
	}
}

//--------------------------------------------------------------
void ofApp::mouseReleased(int x, int y, int button){

}

//--------------------------------------------------------------
void ofApp::mouseEntered(int x, int y){

}

//--------------------------------------------------------------
void ofApp::mouseExited(int x, int y){

}

//--------------------------------------------------------------
void ofApp::windowResized(int w, int h){
	
}

//--------------------------------------------------------------
void ofApp::gotMessage(ofMessage msg){

}

//--------------------------------------------------------------
void ofApp::dragEvent(ofDragInfo dragInfo){ 

}

//--------------------------------------------------------------
void ofApp::attempt_launch_game() {
	if (canSelectGame) {
		if (info[curSelection].is_general_info == false) {
			cout << "launch " << info[curSelection].titleText << endl;
			selectSound.play();
			if (info[curSelection].isWeb) {
				//ofToggleFullscreen();
				launchWeb(info[curSelection].executablePath);
			}
			else {
				launchExe(info[curSelection].executablePath, info[curSelection].executableParams);
			}
		}
	}
}
//--------------------------------------------------------------
void ofApp::launchExe(string _path, string params) {
	if (isFullScreened()) {
		ofToggleFullscreen();
	}

	string path = _path;
	if (use_relative_path) {
		path = games_folder_path + _path;
	}
	//cout << "launch:" << path << endl;

	std::wstring pathTemp = std::wstring(path.begin(), path.end());
	LPCWSTR pathLPC = pathTemp.c_str();

	string command = "open";
	std::wstring commandTemp = std::wstring(command.begin(), command.end());
	LPCWSTR commandLPC = commandTemp.c_str();

	std::wstring paramsTemp = std::wstring(params.begin(), params.end());
	LPCWSTR paramsLPC = paramsTemp.c_str();
	 
	ShellExecute(NULL, commandLPC, pathLPC, paramsLPC, NULL, SW_SHOWDEFAULT);
	
	canSelectGame = false;

	if (closeAfterLaunchingGame) {
		ofExit();
	}
}


//--------------------------------------------------------------
void ofApp::launchWeb(string url) {
	if (isFullScreened()) {
		ofToggleFullscreen();
	}

	std::wstring pathTemp = std::wstring(url.begin(), url.end());
	LPCWSTR pathLPC = pathTemp.c_str();

	ShellExecute(0, 0, pathLPC, 0, 0, SW_MAXIMIZE);

	canSelectGame = false;
	if (closeAfterLaunchingGame) {
		ofExit();
	}
}

//--------------------------------------------------------------
bool ofApp::isFullScreened() {
	return SCREEN_H == ofGetScreenHeight();
}
