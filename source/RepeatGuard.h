#pragma once

/**
    The fleet's repeat guard. Resolume draws each instant two or more times
    (preview, output, thumbnails) with SetTime repeating the same time. A draw
    whose host time moved by less than kRepeatSeconds (and not backwards) is a
    repeat: the plugin draws what it drew last and advances nothing, so OMT
    Out sends one frame per instant and OMT In shows one frame per instant.
    More than kMaxRepeats in a row is a stopped clock, and every draw counts
    again. A host that never calls SetTime gets every draw counted.

    The threshold works in either unit (Resolume sends milliseconds, the
    harness seconds): a repeat is an exact repeat, a frame is at least a few
    milliseconds.
*/
namespace somt
{

class RepeatGuard
{
public:
	static constexpr double kRepeatSeconds = 0.0005;
	static constexpr int kMaxRepeats = 8;

	void setTime( double time )
	{
		now = time;
		haveTime = true;
	}

	/// Call once per draw.
	bool isRepeat()
	{
		if( !haveTime )
			return false;
		if( haveLast )
		{
			const double step = now - last;
			if( step >= 0.0 && step < kRepeatSeconds )
				return ++run <= kMaxRepeats;// a stopped clock counts again past 8
		}
		run = 0;
		last = now;
		haveLast = true;
		return false;
	}

private:
	double now = 0.0;
	double last = 0.0;
	bool haveTime = false;
	bool haveLast = false;
	int run = 0;
};

} // namespace somt
