#include "Document.h"

bool ClipBodyIntersection(short mX, int track, int clip, Document& document)
{
	Clip& pClip = document.m_Tracks[track].m_Clips[clip];

	// Create bounding box
	double x = (pClip.m_StartPos - document.m_HorzPos) / document.m_Zoom;
	double x2 = (pClip.m_StartPos - document.m_HorzPos + pClip.m_Length) / document.m_Zoom;
	RECT rClip = { x , 0, x2, 100 };

	// Mouse is inside a clip bounding box
	if (mX > rClip.left && mX < rClip.right)
		return true;

	return false;
}

bool ClipFrontResizeIntersection(short mX, int track, int clip, Document& document)
{
	Clip& pClip = document.m_Tracks[track].m_Clips[clip];

	// Create bounding box
	double x = (pClip.m_StartPos - document.m_HorzPos) / document.m_Zoom;
	double x2 = (pClip.m_StartPos - document.m_HorzPos + pClip.m_Length) / document.m_Zoom;
	RECT rClip = { x, 0, x + 5, 100 };

	// Mouse is inside a clip bounding box
	if (mX > rClip.left && mX < rClip.right)
		return true;

	return false;
}

bool ClipBackResizeIntersection(short mX, int track, int clip, Document& document)
{
	Clip& pClip = document.m_Tracks[track].m_Clips[clip];

	// Create bounding box
	double x = (pClip.m_StartPos - document.m_HorzPos) / document.m_Zoom;
	double x2 = (pClip.m_StartPos - document.m_HorzPos + pClip.m_Length) / document.m_Zoom;
	RECT rClip = { x2 - 5, 0, x2, 100 };

	// Mouse is inside a clip bounding box
	if (mX > rClip.left && mX < rClip.right)
		return true;

	return false;
}

bool ClipBodyRectIntersection(RECT& rect, int track, int clip, Document& document)
{
	Track& pTrack = document.m_Tracks[track];
	Clip& pClip = pTrack.m_Clips[clip];

	// Create bounding box
	double x = (pClip.m_StartPos - document.m_HorzPos) / document.m_Zoom;
	double x2 = (pClip.m_StartPos - document.m_HorzPos + pClip.m_Length) / document.m_Zoom;
	double tY1 = GetTrackYPos(track, document) - document.m_VertPos;
	double tY2 = tY1 + pTrack.m_TrackHeight;

	RECT rClip = { x , tY1, x2, tY2 };
	RECT rIntersection;

	return IntersectRect(&rIntersection, &rClip, &rect);
}

int TrackBodyIntersection(short mY, Document& document)
{
	// Iterate tracks and check if mouse is in-bounds
	int height = 0;
	for (int iTrack = 0; iTrack < document.m_Tracks.size(); iTrack++)
	{
		Track& track = document.m_Tracks[iTrack];
		int y1 = height - document.m_VertPos;
		int y2 = height + track.m_TrackHeight - document.m_VertPos;

		if (mY > y1 && mY < y2)
			return iTrack;

		height += track.m_TrackHeight;
	}
	return -1;
}

HitTestResult DocumentHitTest(short mX, short mY, Document& doc)
{
	HitTestResult result;

	result.bound = HitTestBounds::OUT_OF_TRACK;
	result.iTrack = TrackBodyIntersection(mY, doc);

	// Out of track bound? Skip
	if (result.iTrack == -1)
		return result;

	Track& track = doc.m_Tracks[result.iTrack];

	result.bound = HitTestBounds::OUT_OF_CLIP;

	// Is track displaying automation? Check for keyframes
	if (track.m_TrackDisplay == TrackDisplayType::AUTOMATION)
	{
		for (int i = (int)track.GetCurrentAutomation().m_Keyframes.size() - 1; i >= 0; i--)
		{
			if (KeyBodyIntersection(mX, mY, result.iTrack, i, doc))
			{
				result.iClip = i;
				result.bound = HitTestBounds::KEY_BODY;
			}
		}

		return result;
	}

	// Loop through clips and check bounding boxes. And do it in reverse, so the front clips are clicked first
	for (int i = (int)track.m_Clips.size() - 1; i >= 0; i--)
	{
		// Check if mouse is in position to resize clips in the front
		if (ClipFrontResizeIntersection(mX, result.iTrack, i, doc))
		{
			result.iClip = i;
			result.bound = HitTestBounds::CLIP_FRONT;
			break;
		}

		// Check if mouse is in position to resize clips in the back
		if (ClipBackResizeIntersection(mX, result.iTrack, i, doc))
		{
			result.iClip = i;
			result.bound = HitTestBounds::CLIP_BACK;
			break;
		}

		// Mouse is inside a clip bounding box
		if (ClipBodyIntersection(mX, result.iTrack, i, doc))
		{
			result.iClip = i;
			result.bound = HitTestBounds::CLIP_BODY;
			break;
		}
	}

	return result;
}

int GetTrackYPos(int iTrack, Document& document)
{
	int height = 0;
	for (int i = 0; i < document.m_Tracks.size(); i++)
	{
		if (i == iTrack)
			return height;

		height += document.m_Tracks[i].m_TrackHeight;
	}

	return 0;
}

bool KeyBodyIntersection(short mX, short mY, int track, int key, Document& document)
{
	Track& trak = document.m_Tracks[track];
	AutomationKeyframe& pKey = document.m_Tracks[track].GetCurrentAutomation().m_Keyframes[key];

	// Create bounding box
	double x = (pKey.m_Time - document.m_HorzPos) / document.m_Zoom;

	double space = trak.GetCurrentAutomation().m_MaxValue - trak.GetCurrentAutomation().m_MinValue;
	double y = GetTrackYPos(track, document) + trak.m_TrackHeight - document.m_VertPos - (pKey.m_Value * (trak.m_TrackHeight / space) - ((trak.m_TrackHeight / space) * trak.GetCurrentAutomation().m_MinValue));

	RECT rKey = { x - 5, y - 5, x + 5, y + 5 };

	// Mouse is inside a clip bounding box
	if (mX > rKey.left and mX < rKey.right and mY > rKey.top and mY < rKey.bottom)
		return true;

	return false;
}

bool IsKeySelected(int iKey, AutomationCurve& curve)
{
	for (int i = 0; i < curve.m_SelKeys.size(); i++)
	{
		if (curve.m_SelKeys[i] == iKey)
			return true;
	}
	return false;
}

double GetScaleFactor(double lastTimeStamp, double nextTimeStamp, double animationTime)
{
	double scaleFactor = 0.0f;
	double midWayLength = animationTime - lastTimeStamp;
	double framesDiff = nextTimeStamp - lastTimeStamp;
	scaleFactor = midWayLength / framesDiff;
	return std::clamp(scaleFactor, 0.0, 1.0);
}

double AutomationCurve::ValueAtTime(double time)
{
	if (m_Keyframes.empty())
		return m_DefaultValue;

	double prevKeyframeTime = m_Keyframes[0].m_Time;
	double prevKeyframeValue = m_Keyframes[0].m_Value;

	if (prevKeyframeTime >= time)
		return prevKeyframeValue;

	for (AutomationKeyframe& keyframe : m_Keyframes)
	{
		if (time > prevKeyframeTime and time < keyframe.m_Time) // The time is in between the current frame and previouse frame
		{
			double scale = GetScaleFactor(prevKeyframeTime, keyframe.m_Time, time); // Calculate scale factor
			double value = std::lerp(prevKeyframeValue, keyframe.m_Value, scale); // Calculate the lerped value

			return value;
		}

		prevKeyframeTime = keyframe.m_Time;
		prevKeyframeValue = keyframe.m_Value;
	}

	return prevKeyframeValue;
}

void AutomationCurve::ClearSelection()
{
	m_SelKeys.clear();
}

void AutomationCurve::SortByTime(double selectionOffset)
{

}

AutomationCurve& Track::GetCurrentAutomation()
{
	return m_Automation[m_CurrentAutomation];
}
